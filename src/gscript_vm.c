/* gscript_vm.c — GoScript's interpreter. See gscript_vm.h. x87: each retail `fstp dword` forced (xf32), the float operands
 * retail moves through fld / fstp too (fq: an sNaN arrives quiet, as retail's), the dword moves as dwords; compares as
 * retail branches (NaN cases noted). Integer arithmetic as retail's: 32-bit wrapping, `div` unsigned, `idiv` signed (a
 * zero or INT_MIN / −1 divisor the operands let through traps as retail's does). Gated calls in retail's order. Retail's
 * stack locals (the 0x404C-byte frame: String1, the RuntimeError buffers, the GoXx records) are the port's locals; the
 * GoXx records reach their set-ups by pointer, as retail's. Throws: RuntimeError (rterror.h). */
#include "gscript_vm.h"
#include <stdio.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactnew.h"
#include "gaistep.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gload.h"
#include "gmotion.h"
#include "gobj.h"
#include "gplitem.h"
#include "gscr_act.h"
#include "gscr_actor.h"
#include "gscr_env.h"
#include "gscr_flow.h"
#include "gscr_mesh.h"
#include "gscr_obj.h"
#include "gscr_scene.h"
#include "gscr_sys.h"
#include "gscr_win.h"
#include "gscr_wnd.h"
#include "gscr_xx.h"
#include "gscript.h"
#include "gsound.h"
#include "gxxnew.h"
#include "pacer.h"
#include "pstats.h"
#include "rsprite.h"
#include "rterror.h"
#include "retail_data.h"

static uint8_t s_halt, s_scene_on, s_ta_unset, s_loaded, s_menu_flags[15];
static int32_t s_flags[0x180], s_busy[2], s_busy_any, s_ending, s_579d5c, s_hurt, s_hp_at_level;
static rflash s_flash;
static uint32_t s_fade_key, s_overlay, s_clamp[4];
static float s_fade[4], s_diff_mul;
static gplayer *s_players[3];
const char *const gscript_vm_scenes[GSV_SCENES] = {
    "s_05\\s_0500", "s_06\\s_0600", "s_10\\s_1000", "s_10\\s_1010", "s_10\\s_1016", "s_20\\s_2001", "s_20\\s_2018",
    "s_30\\s_3013", "s_30\\s_3021", "s_50\\s_5300", "s_50\\s_5307", "s_50\\s_5317", "s_55\\s_5500", "s_55\\s_5513",
    "s_55\\s_5525" };
RETAIL_GLOBAL(0x53367c, const int32_t, gscript_vm_gems, [10]) = { 200, 201, 202, 203, 204, 275, 276, 277, 278, 279 };
gscript_vm_refs g_gscript_vm = { &s_halt, s_flags, s_busy, &s_busy_any, &s_flash, &s_fade_key, s_fade, &s_overlay, &s_loaded,
                                 s_clamp, &s_ta_unset, &s_scene_on, &s_ending, &s_579d5c, &s_hurt, &s_hp_at_level, &s_diff_mul,
                                 s_menu_flags, s_players, gscript_vm_scenes, "s_06\\s_0699", gscript_vm_gems };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline float df(const int32_t *p) { float f; memcpy(&f, p, 4); return f; }   /* an operand read as a float */
static inline float fq(const int32_t *p) { return xf32(df(p)); }                    /* … moved through fld / fstp */
static inline uint32_t fbits(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }
static inline float bf32(int32_t b) { float f; memcpy(&f, &b, 4); return f; }       /* a dword operand handed on as a float */
#define SRC ".\\object\\go_script.cpp"                /* .rdata 0x533630 */
#define PI_F 0x1.921fb6p+1f                           /* .rdata 0x5312b4 (and −: 0x5336b4) */

/* RuntimeError(line, go_script.cpp, 0x4c3f70's message from hr and `what` into retail's 300-byte buffer) */
static _Noreturn void vm_error(int line, unsigned long hr, const char *what)
{
    char msg[300];
    rt_format(msg, sizeof msg, (int32_t)hr, what, 0);                 /* 0x4c3f70 */
    rt_throw(line, SRC, msg);                                         /* 0x4c4420 + _CxxThrowException */
}

/* the undefined opcodes / funcids: sprintf (0x4f6444) "Undefined instruction [%d]%s" (.rdata 0x53365c) into retail's
 * 104-byte buffer (unbounded: the port's is bounded) */
static _Noreturn void bad_op(int line, unsigned long hr, uint32_t op, const char *name)
{
    char buf[104 + 0x50];
    snprintf(buf, sizeof buf, "Undefined instruction [%d]%s", (int)op, name);
    vm_error(line, hr, buf);
}

/* a GoXx: the pool's slot (0x403680, NULL when full) constructed (0x4a12e0); retail's catch (the pool's free 0x403a60, SEH
 * states 0..6) cannot run: the constructor doesn't throw */
static gxx *vm_xx_new(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return o ? xx_new(o) : 0;
}

/* a clamp to [0, 1] (fcom test 5 jp: NaN kept) */
static float clamp01(float v)
{
    if (v < 0.0f) return 0.0f;
    if (1.0f < v) return 1.0f;
    return v;
}

/* FUN_00491660 (thiscall): the script's run — halted, nothing; asleep, a run counted down (still asleep: done); else from pc
 * through entry 0 of its file until a yield (95), a sleep (97), an unmet wait (pc back onto it), an end (opcode 1, funcid
 * 49) or the code's end (both: the busy counter released, the script dead). pc and the entry's len are re-read each
 * instruction (callees move pc: 57's, 82's); the entry and the code base are the run's (retail's var_4058 / var_404C) */
void script_run(gscript *s)
{
    const gscript_vm_refs *r = &g_gscript_vm;
    const gscript_vm_calls *C = &g_gscript_vm_calls;
    if (*r->halt) return;
    int32_t w = s->wait;
    if (w) {
        s->wait = --w;
        if (w) return;
    }
    const gmot_tab *t = (const gmot_tab *)(const void *)s->file;     /* (gregion.h's view of the handle) */
    const gmot_ent *e = mot_entry(t, 0);                              /* 0x402160 */
    if (!e) return;
    const int32_t *code = (const int32_t *)(t->code + e->ofs);
#define STR(k, i) C->u490a80_##k(s->file, e, (i))                    /* a string operand (ESP − k: pushes before it) */
#define VAR(k, i) C->u490af0_##k(s, r->flags, (uint32_t)(i))         /* a variable */
#define REWIND() do { s->pc -= len + 1; return; } while (0)          /* an unmet wait: pc back onto the call (relative) */
    for (;;) {
        uint32_t pc = s->pc;
        if (pc >= e->len) break;
        const uint32_t ins = (uint32_t)code[pc];
        const uint32_t len = ins & 0xfff;
        s->pc = ++pc;
        switch (ins >> 24) {
        case 0: continue;
        case 1: goto end;
        case 2: break;
        case 3: case 11: s->pc = (uint32_t)code[pc]; continue;
        case 4: s->pc = pc + 1; continue;
        case 5: case 6: case 7: case 8: case 9: case 10: {
            const uint32_t to = (uint32_t)code[pc];
            int take;
            s->pc = pc + 1;
            switch (ins >> 24) {
            case 5: take = s->reg < 0; break;
            case 6: take = s->reg == 0; break;
            case 7: take = s->reg <= 0; break;
            case 8: take = s->reg > 0; break;
            case 9: take = s->reg != 0; break;
            default: take = s->reg >= 0; break;
            }
            if (take) s->pc = to;
            continue;
        }
        case 12: s->reg = 0; continue;
        case 14: s->reg = code[pc]; s->pc = pc + 1; continue;
        case 15: s->reg = (int32_t)((uint32_t)s->reg + (uint32_t)code[pc]); s->pc = pc + 1; continue;
        case 16: s->reg = (int32_t)((uint32_t)s->reg - (uint32_t)code[pc]); s->pc = pc + 1; continue;
        case 17: s->reg &= code[pc]; s->pc = pc + 1; continue;
        case 18: s->reg |= code[pc]; s->pc = pc + 1; continue;
        case 19: s->reg ^= code[pc]; s->pc = pc + 1; continue;
        default: bad_op(1646, 0x80004005ul, ins >> 24, s->name);
        }
        /* opcode 2: funcid (ins >> 12) & 0xFFF on d[0 .. len) */
        const int32_t *d = code + pc;
        const uint32_t npc = pc + len;                                /* var_4054 */
        s->pc = npc;
        const uint32_t fn = (ins >> 12) & 0xfff;
        int32_t *p, *q;
        uint32_t v;
        switch (fn) {
        case 0: {                                                     /* a named event (retail copies it to String1 first,
                                                                       * unbounded) */
            const char *n = STR(0, d[0]);
            if (!crt_stricmp(n, "ResetBossHurt")) {                   /* .rdata 0x533730 */
                *r->hurt = 0;
                *r->hp_at_level = 0;
            } else if (!crt_stricmp(n, "BeatBoss")) C->u4c01c0();    /* 0x533724 */
            else if (!crt_stricmp(n, "BeatDemiGalba")) { C->u4c01c0(); C->u4c0220(); }   /* 0x533714 */
            else if (!crt_stricmp(n, "BeatGeis")) { C->u4c01c0(); C->u4c0250(); }        /* 0x533708 */
            else if (!crt_stricmp(n, "BeatZonplas")) { C->u4c01c0(); C->u4c0280(); }     /* 0x5336fc */
            else if (!crt_stricmp(n, "BeatUdMeiyu")) { C->u4c01c0(); C->u4c02b0(); }     /* 0x5336f0 */
            else if (!crt_stricmp(n, "BeatOrjugan")) { C->u4c01c0(); C->u4c02e0(); }     /* 0x5336e4 */
            else if (!crt_stricmp(n, "BeatErnst")) { C->u4c01c0(); C->u4c0310(); }       /* 0x5336d8 */
            else if (!crt_stricmp(n, "BeatNapishtim")) { C->u4c01c0(); C->u4c0340(); }   /* 0x5336c8 */
            else if (!crt_stricmp(n, "BeatMajuunun")) { C->u4c01c0(); C->u4c0390(); }    /* 0x5336b8 */
            continue;
        }
        case 40: C->u43ecd0(STR(0, d[0])); continue;
        case 41: C->u43f110(STR(0, d[0])); continue;
        case 42: C->u43f2e0(STR(0, d[0])); continue;
        case 43: C->u440940(STR(0, d[0])); continue;
        case 44: C->u4402c0(STR(0, d[0])); continue;
        case 45: C->map_place(STR(0, d[0])); continue;
        case 46: C->u43f980(STR(0, d[0])); continue;
        case 47: C->u43d560(fq(d), fq(d + 1)); continue;
        case 48: C->u43d540(d[0], fq(d + 1)); continue;
        case 49: C->u43d460(STR(0, d[0])); goto end;
        case 50: case 51: case 59: case 140: continue;
        case 52: C->u43d410(d[0]); continue;
        case 53: C->u446d10(d[0], d + 1); continue;
        case 54: C->u4458a0(d[0], d[1], d + 2); continue;
        case 55: C->script_start(STR(10, d[0]), 0, (int32_t)len - 1, (int32_t)(uintptr_t)(d + 1), 0); continue;
        case 56: C->u490df0(s, STR(4, d[0]), d[1]); continue;
        case 57: C->u491020(s, d[0]); continue;
        case 58: C->u490db0(s); continue;
        case 60: C->bgm_play(d[0], 1); continue;
        case 61: C->u43d430(d[0]); continue;
        case 62: gs_play(d[0], d[1]); continue;                      /* 0x4432a0 */
        case 63: gs_play_at(d[0], (const float *)(d + 1)); continue;  /* 0x4432f0 */
        case 64: C->u443e10(d[0], d[1], 0.0f, 0.0f, 0.0f); continue;
        case 65: C->u443340(d[0], d[1]); continue;
        case 66: C->u43d450(d[0], d[1]); continue;
        case 67: C->u443350(d[0], d[1], d[2]); continue;
        case 68: C->u490e20(s, d, d[3], d[4]); continue;
        case 69: C->u490e60(s, d[0], d[1]); continue;
        case 70: r->flash->alpha = clamp01(fq(d)); continue;          /* through var_4054 */
        case 71: r->flash->target = clamp01(fq(d)); continue;
        case 72:
            r->flash->rgb = (uint32_t)d[0] & 0xffffffu;
            r->flash->rgb2 = (uint32_t)d[1] & 0xffffffu;
            continue;
        case 73: *r->fade_key = d[0] ? 0x01000001u : 0x09000000u; continue;
        case 74: {                                                    /* 1 / n (unsigned: fild + 2^32 when negative, .rdata
                                                                       * 0x52dd58) */
            long double x = (long double)d[0];
            if (d[0] < 0) x += 0x1p32f;
            r->flash->speed = xf32(1.0L / x);
            continue;
        }
        case 75: {
            r->fade[0] = fq(d);
            r->fade[1] = fq(d + 1);
            if (r->fade[0] == 0.0f) continue;                         /* fcomp test 44h jnp: NaN goes on */
            *r->overlay = 1;
            const char *n = STR(0, d[2]);
            if (!n) continue;
            *r->loaded = 0;
            C->u490df0(s, n, d[3]);
            continue;
        }
        case 76: r->fade[2] = fq(d); r->fade[3] = fq(d + 1); continue;
        case 77: {                                                    /* dword moves */
            gvisit *vi = g_gload.visit;
            memcpy(vi->shake_amp, d, 12);
            vi->unk_978 = d[3];
            continue;
        }
        case 79: C->u4914a0(s, STR(0, d[0])); continue;
        case 80: C->u496d90(s); continue;
        case 81: {
            const char *b = STR(0, d[3]), *a = STR(4, d[2]);
            C->u497190(s, d[0], d[1], a, b);
            continue;
        }
        case 82: C->u497590(s, d, len, e); continue;
        case 83: C->u497490(s, d, d[2], STR(0, d[3])); continue;
        case 84: C->u497770(s); continue;
        case 85: {
            const char *b = STR(0, d[1]), *a = STR(4, d[0]);
            C->u496eb0(s, a, b);
            continue;
        }
        case 86: C->u496ee0(s, STR(0, d[0])); continue;
        case 87: C->u496fc0(s, d[0]); continue;
        case 88: C->u496fd0(s); continue;
        case 89: C->u496fe0(s, STR(0, d[0])); continue;
        case 90: C->u4979e0(s, STR(4, d[0]), d + 1); continue;
        case 91: C->u4978c0(s, STR(0, d[0])); continue;
        case 92: C->u4978e0(s, STR(10, d[0]), d + 1, d[3], d[4], d[5]); continue;
        case 93: C->u497960(s, STR(4, d[0]), d + 1); continue;
        case 94: C->u4979a0(s, STR(4, d[0]), d[1]); continue;
        case 95: return;
        case 96:                                                      /* unmet: pc = the call (absolute, from var_4054) */
            if (C->u490a50(&r->flash->alpha)) continue;
            s->pc = npc - len - 1;
            return;
        case 97:
            s->wait = d[0] - 1;
            if (s->wait < 0) s->wait = 0;
            return;
        case 98: if (!C->u4973c0(s)) REWIND(); continue;
        case 99: if (!C->u496de0(s)) REWIND(); continue;
        case 100: if (!C->u497470(s)) REWIND(); continue;
        case 101: if (!C->u495400(s, d[0], d + 1, fq(d + 4))) REWIND(); continue;
        case 102: if (!C->u495470(s, d[0], d + 1, fq(d + 4), fq(d + 5))) REWIND(); continue;
        case 103: if (!C->u495500(s, d[0], d + 1, d + 4)) REWIND(); continue;
        case 104: if (!C->u496e80(s, d[0], d[1])) REWIND(); continue;
        case 105: if (!C->u491140(s, STR(0, d[0]))) REWIND(); continue;
        case 106: if (C->u494b90(s, d[0])) REWIND(); continue;        /* waits while it holds */
        case 107:
            if (d[1] == *VAR(0, d[0])) continue;
            s->pc = npc - len - 1;
            return;
        case 108: if (!C->u496660(s)) REWIND(); continue;
        case 109: if (!C->u496700(s)) REWIND(); continue;
        case 110: C->u4952a0(s, d[0], d[1], d + 2, fq(d + 5)); continue;
        case 111: C->u4947d0(s, d[0]); continue;
        case 112: C->u494900(s, d[0], fq(d + 1)); continue;
        case 113: C->u494940(s, d[0], d[1]); continue;
        case 114: C->u494820(s, d[0], d[1]); continue;
        case 115: C->u494870(s, d[0], d + 1); continue;
        case 116: C->u4948b0(s, d[0], fq(d + 1)); continue;
        case 117: s->reg = C->u495400(s, d[0], d + 1, fq(d + 4)); continue;
        case 118: s->reg = C->u495470(s, d[0], d + 1, fq(d + 4), fq(d + 5)); continue;
        case 119: s->reg = C->u495500(s, d[0], d + 1, d + 4); continue;
        case 120: s->reg = C->u494b90(s, d[0]); continue;
        case 121: C->u494a70(s, d[0], d + 1, fq(d + 3), fq(d + 4)); continue;
        case 122: C->u494c10(s, d[0], d[1]); continue;
        case 123: C->u4947f0(s, d[0], STR(0, d[1])); continue;
        case 124: C->u494bd0(s, d[0], d[1]); continue;
        case 125: C->u494c50(s, d[0], d[1]); continue;
        case 126: C->u494cd0(s, d[0], d[1], fq(d + 2)); continue;
        case 127: C->u494d00(s, d[0], d[1]); continue;
        case 128: C->u494d40(s, d[0], d[1], d[2]); continue;
        case 129: C->u4949a0(s, d[0], fq(d + 1)); continue;
        case 130: C->u494a00(s, d[0], d + 1); continue;
        case 131: C->u494a30(s, d[0], d[1]); continue;
        case 132: C->u494d70(s, d[0], d[1]); continue;
        case 133: C->u494da0(s, d[0], d[1]); continue;
        case 134: C->u494dd0(s, d[0], d[1]); continue;
        case 135: C->u491190(s, d[0], fq(d + 1), d[2], d + 3); continue;
        case 136: C->u491240(s, d[0], d + 1, fq(d + 4)); continue;
        case 137: C->u4912b0(s, d[0], d[1], fq(d + 2), fq(d + 3), fq(d + 4), fq(d + 5), d[6]); continue;
        case 138: C->u490ed0(s, d[0], d[1]); continue;
        case 139: C->u490f00(s, d[0]); continue;
        case 141: C->u495b50(s, STR(0, d[0])); continue;
        case 142: C->u495bb0(s, STR(8, d[0]), fq(d + 1), d[2]); continue;
        case 143: C->u495c00(s, STR(4, d[0]), fq(d + 1)); continue;
        case 144: C->u495c20(s, STR(c, d[0]), d[1], d[2], 0); continue;
        case 253: C->u495c20(s, STR(c, d[0]), d[1], d[2], d[3]); continue;   /* (into 144's code) */
        case 145: C->u494e70(s, d[0], d[1]); continue;
        case 146: C->u495d70(s, STR(4, d[0]), d[1]); continue;
        case 147: {
            const char *b = STR(4, d[1]), *a = STR(8, d[0]);
            C->u496590(s, a, b, d[2]);
            continue;
        }
        case 148: C->u495cb0(s, STR(c, d[0]), d + 1, fq(d + 4), fq(d + 5)); continue;
        case 149: C->u4967a0(s, len, d); continue;
        /* the register and the variables (0x490af0 in retail's order; flag writes 155 158 159 report to 0x4c03c0) */
        case 150: s->reg = d[1] == *VAR(0, d[0]); continue;
        case 151: q = VAR(0, d[1]); p = VAR(0, d[0]); s->reg = *q == *p; continue;
        case 152: p = VAR(8, d[0]); s->reg = mot_cmp(*p, (uint32_t)d[1], d[2]); continue;
        case 153: v = (uint32_t)*VAR(0, d[2]); p = VAR(8, d[0]); s->reg = mot_cmp(*p, (uint32_t)d[1], (int32_t)v); continue;
        case 154: v = (uint32_t)s->reg; p = VAR(8, d[0]); s->reg = mot_cmp(*p, (uint32_t)d[1], (int32_t)v); continue;
        case 155: *VAR(0, d[0]) = d[1]; C->u4c03c0(); continue;
        case 156: q = VAR(0, d[1]); p = VAR(0, d[0]); *p = *q; continue;
        case 157: p = VAR(0, d[0]); *p = s->reg; continue;
        case 158: p = VAR(0, d[0]); *p = (int32_t)((uint32_t)*p + (uint32_t)d[1]); C->u4c03c0(); continue;
        case 159: p = VAR(0, d[0]); q = VAR(0, d[1]); *p = (int32_t)((uint32_t)*p + (uint32_t)*q); C->u4c03c0(); continue;
        case 160: p = VAR(0, d[0]); *p = (int32_t)((uint32_t)*p - (uint32_t)d[1]); continue;
        case 161: p = VAR(0, d[0]); q = VAR(0, d[1]); *p = (int32_t)((uint32_t)*p - (uint32_t)*q); continue;
        case 162: p = VAR(0, d[0]); *p = (int32_t)((uint32_t)d[1] * (uint32_t)*p); continue;
        case 163: p = VAR(0, d[0]); q = VAR(0, d[1]); *p = (int32_t)((uint32_t)*q * (uint32_t)*p); continue;
        case 164:
            if (!(v = (uint32_t)d[1])) vm_error(730, 0x80004005ul, "FUNCID_FLAG_DIVINT: divide by 0");   /* .rdata 0x52c128 */
            p = VAR(0, d[0]);
            *p = (int32_t)((uint32_t)*p / v);
            continue;
        case 165: {
            const int32_t dv = *VAR(0, d[1]);
            if (!dv) vm_error(739, 0x80004005ul, "FUNCID_FLAG_DIVFLAG: divide by 0");   /* 0x52c104 */
            p = VAR(0, d[0]);
            *p = *p / dv;
            continue;
        }
        case 166:
            if (!(v = (uint32_t)d[1])) vm_error(748, 0x80004005ul, "FUNCID_FLAG_MODINT: divide by 0");   /* 0x52c0e4 */
            p = VAR(0, d[0]);
            *p = (int32_t)((uint32_t)*p % v);
            continue;
        case 167: {
            const int32_t dv = *VAR(0, d[1]);
            if (!dv) vm_error(757, 0x80004005ul, "FUNCID_FLAG_MODFLAG: divide by 0");   /* 0x52c0c0 */
            p = VAR(0, d[0]);
            *p = *p % dv;
            continue;
        }
        case 168: p = VAR(0, d[0]); *p &= d[1]; continue;
        case 169: p = VAR(0, d[0]); q = VAR(0, d[1]); *p &= *q; continue;
        case 170: p = VAR(0, d[0]); *p |= d[1]; continue;
        case 171: p = VAR(0, d[0]); q = VAR(0, d[1]); *p |= *q; continue;
        case 172: p = VAR(0, d[0]); *p ^= d[1]; continue;
        case 173: p = VAR(0, d[0]); q = VAR(0, d[1]); *p ^= *q; continue;
        case 174: p = VAR(0, d[0]); q = VAR(4, d[1]); *p &= (int32_t)mot_shift((uint32_t)*q, d[2]); continue;
        case 175: p = VAR(0, d[0]); q = VAR(4, d[1]); *p |= (int32_t)mot_shift((uint32_t)*q, d[2]); continue;
        case 176: p = VAR(0, d[0]); q = VAR(4, d[1]); *p ^= (int32_t)mot_shift((uint32_t)*q, d[2]); continue;
        case 177: *VAR(0, d[0]) = 0; continue;
        case 178: p = VAR(0, d[0]); *p = ~*p; continue;
        case 179: p = VAR(0, d[0]); *p = (int32_t)(0u - (uint32_t)*p); continue;
        case 180: p = VAR(0, d[0]); *p = (int32_t)((uint32_t)*p * (uint32_t)*p); continue;
        case 181: p = VAR(0, d[0]); *p = (int32_t)mot_shift((uint32_t)*p, d[1]); continue;
        case 182: s->reg = *r->ta_unset == 0; continue;
        case 183: s->reg = ps_equipped((uint32_t)d[0]); continue;      /* 0x445750 */
        case 184: case 185: p = VAR(0, d[0]); s->reg = s->reg == *p; continue;
        case 186: s->reg = mot_cmp(s->reg, (uint32_t)d[0], d[1]); continue;
        case 187: v = (uint32_t)*VAR(0, d[1]); s->reg = mot_cmp(s->reg, (uint32_t)d[0], (int32_t)v); continue;
        case 188: s->reg = d[0]; continue;
        case 189: s->reg = *VAR(0, d[0]); continue;
        case 190: s->reg = (int32_t)((uint32_t)s->reg + (uint32_t)d[0]); continue;
        case 191: v = (uint32_t)*VAR(0, d[0]); s->reg = (int32_t)((uint32_t)s->reg + v); continue;
        case 192: s->reg = (int32_t)((uint32_t)s->reg - (uint32_t)d[0]); continue;
        case 193: v = (uint32_t)*VAR(0, d[0]); s->reg = (int32_t)((uint32_t)s->reg - v); continue;
        case 194: s->reg = (int32_t)((uint32_t)d[0] * (uint32_t)s->reg); continue;
        case 195: v = (uint32_t)*VAR(0, d[0]); s->reg = (int32_t)(v * (uint32_t)s->reg); continue;
        case 196:
            if (!(v = (uint32_t)d[0])) vm_error(882, 0x80004005ul, "FUNCID_REG_DIVINT: divide by 0");   /* 0x52bfec */
            s->reg = (int32_t)((uint32_t)s->reg / v);
            continue;
        case 197:                                                     /* the index tested, not the value (quirk) */
            if (!d[0]) vm_error(891, 0x80004005ul, "FUNCID_REG_DIVFLAG: divide by 0");   /* 0x52bfb4 */
            p = VAR(0, d[0]);
            s->reg = s->reg / *p;
            continue;
        case 198:
            if (!(v = (uint32_t)d[0])) vm_error(900, 0x80004005ul, "FUNCID_REG_MODINT: divide by 0");   /* 0x52bf94 */
            s->reg = (int32_t)((uint32_t)s->reg % v);
            continue;
        case 199:                                                     /* the index tested (quirk) */
            if (!d[0]) vm_error(909, 0x80004005ul, "FUNCID_REG_MODFLAG: divide by 0");   /* 0x52bf74 */
            p = VAR(0, d[0]);
            s->reg = s->reg % *p;
            continue;
        case 200: s->reg &= d[0]; continue;
        case 201: v = (uint32_t)*VAR(0, d[0]); s->reg &= (int32_t)v; continue;
        case 202: s->reg |= d[0]; continue;
        case 203: v = (uint32_t)*VAR(0, d[0]); s->reg |= (int32_t)v; continue;
        case 204: s->reg ^= d[0]; continue;
        case 205: v = (uint32_t)*VAR(0, d[0]); s->reg ^= (int32_t)v; continue;
        case 206: p = VAR(4, d[0]); s->reg &= (int32_t)mot_shift((uint32_t)*p, d[1]); continue;
        case 207: p = VAR(4, d[0]); s->reg |= (int32_t)mot_shift((uint32_t)*p, d[1]); continue;
        case 208: p = VAR(4, d[0]); s->reg ^= (int32_t)mot_shift((uint32_t)*p, d[1]); continue;
        case 209: s->reg = 0; continue;
        case 210: s->reg = ~s->reg; continue;
        case 211: s->reg = (int32_t)(0u - (uint32_t)s->reg); continue;
        case 212: s->reg = (int32_t)((uint32_t)s->reg * (uint32_t)s->reg); continue;
        case 213: s->reg = (int32_t)mot_shift((uint32_t)s->reg, d[0]); continue;
        case 214: q = VAR(0, d[1]); p = VAR(0, d[0]); s->reg = *q & *p; continue;
        case 215: q = VAR(0, d[1]); p = VAR(0, d[0]); s->reg = *q | *p; continue;
        case 216: q = VAR(0, d[2]); v = d[3] == *q; p = VAR(0, d[0]); s->reg = (int32_t)(v & (uint32_t)(d[1] == *p)); continue;
        case 217: q = VAR(0, d[2]); v = d[3] == *q; p = VAR(0, d[0]); s->reg = (int32_t)(v | (uint32_t)(d[1] == *p)); continue;
        /* the game's state */
        case 218: C->u496f60(s); continue;
        case 219: C->u43d000(STR(0, d[0])); continue;
        case 220: C->u4951d0(s, d[0], d + 1); continue;
        case 221: if (!C->u495da0(s, STR(0, d[0]))) REWIND(); continue;
        case 222: C->u495b80(s, STR(4, d[0]), d[1]); continue;
        case 223: C->u494fb0(s, d[0], fq(d + 1), fq(d + 2), d[3]); continue;
        case 224: C->u496f90(s, STR(0, d[0])); continue;
        case 225: {
            gvisit *vi = g_gload.visit;
            vi->unk_981 = d[0] != 0;
            if (vi->unk_981) vi->unk_97c = (uint32_t)d[1];
            continue;
        }
        case 226: {                                                   /* the map by directory is the one before */
            s->reg = 0;
            const uint16_t *m = C->u440b30(STR(4, d[0]), 1);
            if (m && *m == (uint32_t)g_gload.visit->prev_map) s->reg = 1;
            continue;
        }
        case 227: {                                                   /* a GoXx light (sub 20) at d[1..3]: colours from three
                                                                       * 0xRRGGBB through g_u8f, d[7..15] its terms and keys,
                                                                       * d[0] the light */
            gxx *x = vm_xx_new();
            if (!x) continue;
            gxx_lightrec k;                                           /* Buffer */
            memset(&k, 0, sizeof k);
            k.light = (uint32_t)d[0];
            memcpy(x->pos, d + 1, 12);
            for (int i = 0; i < 3; i++) {
                const uint32_t c = (uint32_t)d[4 + i];
                k.color[i][0] = xf32(g_u8f[(c >> 16) & 0xff]);        /* .rdata 0x5373d0 */
                k.color[i][1] = xf32(g_u8f[(c >> 8) & 0xff]);
                k.color[i][2] = xf32(g_u8f[c & 0xff]);
            }
            memcpy(k.a, d + 7, 12);
            memcpy(k.b, d + 10, 12);
            k.dur[0] = (uint32_t)d[13];
            k.dur[1] = (uint32_t)d[14];
            k.loop = (uint32_t)d[15];
            xx_light_init(x, &k);                                     /* 0x4a1ec0 */
            continue;
        }
        case 228: {
            gvisit *vi = g_gload.visit;
            vi->unk_9ac = fq(d);
            vi->unk_9b0 = fq(d + 1);
            vi->unk_9a8 = fbits(fq(d + 2));                           /* fstp dword: a float into the dword */
            vi->unk_9b4 = (uint32_t)d[3];
            continue;
        }
        case 229: {
            const char *n = STR(0, d[2]);
            C->u495d40(s, d[0], d[1], n);
            C->u4c03c0();
            continue;
        }
        case 230: C->u494e00(s, d[0], d + 1, d + 3, fq(d + 5)); continue;
        case 231: status_cure(2); continue;                           /* 0x44e990 */
        case 232:                                                     /* full HP (999, .rdata 0x52fbec): the HUD, every stat
                                                                       * recomputed, the player revived */
            if (hp_add(999.0f)) {                                     /* 0x46c7a0 */
                hp_hud();                                             /* 0x46c760 */
                g_ps->dirty |= 0x75u;
                C->ps_update();
                gplayer *pl = r->players[0];
                if (pl) C->u4504c0(pl, 0);                            /* push 0 */
            }
            continue;
        case 233: if (d[0]) C->ps_auras(); else C->u44e9c0(); continue;
        case 234: C->u494ed0(s, d[0], fq(d + 1)); continue;
        case 235: case 262: {                                         /* an item dropped at d[1..3] (262: into slot d[4]); the
                                                                       * stats report */
            const float at[3] = { fq(d + 1), fq(d + 2), fq(d + 3) };  /* var_4014 / var_4020 */
            const int32_t id = d[0];                                  /* var_4054 / var_4050 */
            const int32_t slot = fn == 262 ? d[4] : 0;                /* 262: var_4054 */
            xx_items(&id, 1, 0x238, 1, 0, 0, 0x1d, at, 0x1.ccccccp-1f /* 0x52fe90 */, 0.0f, 0x1.47ae14p-7f /* 0x52fe50 */,
                     0x1.70a3d8p-5f /* 0x53138c */, 0x1.47ae14p-5f /* 0x5313b0 */, 0x1.0a3d70p-4f /* 0x5336b0 */,
                     -PI_F, PI_F, 0, fn == 262 ? &slot : 0);          /* 0x4a8460 */
            C->u4c03c0();
            continue;
        }
        case 236: C->u494ad0(s, d[0], d + 1, fq(d + 4), fq(d + 5)); continue;
        case 237:
            C->u494ef0(s, d[0], d[1], d[2], d[3], d[4], d[5], d[6], d[7], d[8], fq(d + 9), fq(d + 10), fq(d + 11), fq(d + 12),
                       fq(d + 13), d[14], d[15], d[16], fq(d + 17), fq(d + 18), fq(d + 19), fq(d + 20), fq(d + 21));
            continue;
        case 238: C->u4979c0(s, STR(4, d[0]), fq(d + 1)); continue;
        case 239: {
            const char *b = STR(0, d[2]), *a = STR(4, d[1]);
            C->u495730(s, d[0], a, b);
            continue;
        }
        case 240:                                                     /* HP to max, the player's copy of the stats */
            C->u42f310(d[0]);
            g_ps->stats.hp = xf32(g_ps->stats.max_hp);
            goto stats_copy;
        case 241:
            C->u42f3e0_0(0, d[0]);
            C->u42f3e0_8(1, d[0]);
            C->u42f3e0_10(2, d[0]);
        stats_copy: {
            gplayer *pl = r->players[0];
            if (pl) memcpy((uint8_t *)pl + 0xd4, &g_ps->stats, sizeof(pstats));   /* rep movsd 13 */
            continue;
        }
        case 242: gold_add(d[0]); continue;                           /* 0x46c880 (AL unread) */
        case 243: *(int32_t *)((uintptr_t)g_ps->equip.acc + (uint32_t)d[0] * 4u) = d[1]; continue;   /* unchecked */
        case 244: C->u495d10(s, STR(4, d[0]), d + 1); continue;
        case 245: {                                                   /* the map record's scene set / the map has a scene */
            const uint32_t m = (uint32_t)g_gload.visit->map;
            if (*r->scene_on) {
                s->reg = strcmp((const char *)(*g_gmapload.maps + 0xe8u * m + 0x84), "") != 0;   /* "" .rdata 0x52c549 */
                continue;
            }
            if (m >= 0x69u && m <= 0x6cu) s->reg = 0;
            else if (m >= 0x84u && m <= 0x89u) s->reg = 0;
            else s->reg = m < 0xc1u;
            continue;
        }
        case 246:                                                     /* to the record's scene, or the ending's */
            if (*r->scene_on)
                C->u490df0(s, (const char *)(*g_gmapload.maps + 0xe8u * (uint32_t)g_gload.visit->map + 0x84), 0);
            else if (*r->ending == 1 && *r->unk_579d5c) C->u490df0(s, r->s0699, 0);
            else C->u490df0(s, r->scenes[*r->ending], 0);             /* unchecked */
            continue;
        case 247: xx_pickups_rgb(r->gems, 10, 10, (const float *)d, 1, 0, 0, 0); continue;   /* 0x4a8850 */
        case 248:
            C->xx_blood(5, 0xff550a00u, 2, 24, 0x1.4cccccp+0f /* 0x52f81c */, 0x1.ccccccp+0f /* 0x52f820 */, (const float *)d,
                        1.25f /* 0x531084 */, 1, 0);
            continue;
        case 249: s->reg = (uint32_t)((int32_t)random_u15() % 100) < (uint32_t)d[0]; continue;   /* 0x40cfa0 */
        case 250: {                                                   /* GoXx sub 22: d[0..8] dwords, d[9..10] floats */
            gxx *x = vm_xx_new();
            if (!x) continue;
            uint32_t k[11];                                           /* var_4008 */
            memset(k, 0, sizeof k);
            k[9] = fbits(fq(d + 9));
            k[10] = fbits(fq(d + 10));
            memcpy(k, d, 36);
            C->u4a4070(x, k);
            continue;
        }
        case 251: {
            gxx *x = vm_xx_new();
            if (x) C->u4a1f30(x);
            continue;
        }
        case 252: gload_ckpt(); continue;                             /* 0x4457f0 */
        case 254: C->u495020(s, d[0], d[1]); continue;
        case 255: C->u495060(s, d[0], fq(d + 1)); continue;
        case 256: {                                                   /* GoXx sub 24: d[3..10], then d[0..2] */
            gxx *x = vm_xx_new();
            if (!x) continue;
            uint32_t k[11];                                           /* var_3FDC */
            memcpy(k + 8, d, 12);
            memcpy(k, d + 3, 32);
            C->u4a1f90(x, k);
            continue;
        }
        case 257: {
            gxx *x = vm_xx_new();
            if (x) C->u4a1ff0(x, STR(0, d[0]));
            continue;
        }
        case 258: {
            gxx *x = vm_xx_new();
            if (x) C->u4a7a30(x);
            continue;
        }
        case 259: pacer_stamp(); C->u40c2b0(); continue;              /* 0x4dcf70 */
        case 260: if (pacer_elapsed_ms() < (uint32_t)d[0]) REWIND(); continue;   /* 0x4dcfc0 */
        case 261: {                                                   /* GoXx sub 5: d[0..5], 0, d[6], byte 1 */
            gxx *x = vm_xx_new();
            if (!x) continue;
            uint32_t k[9] = { 0 };                                    /* var_4044 */
            memcpy(k, d, 24);
            k[7] = (uint32_t)d[6];
            k[8] = 1;
            C->u4a1730(x, k);
            continue;
        }
        case 263: fx_preload(d[0]); continue;                         /* 0x443270 */
        case 264: memcpy(r->clamp, d, 16); continue;
        case 265: C->u4950e0(d[0]); continue;
        case 266: pad_cue(d[0]); continue;                            /* 0x4d3dc0 */
        case 267: C->u495650(s, STR(0, d[0])); continue;
        case 268: C->u4958c0(d[0], d + 1); continue;
        case 269: C->u495080(s, d[0]); continue;
        case 270: s->reg = C->u494b50(s, d[0]); continue;
        case 271: p = VAR(0, d[0]); s->reg = ps_item_cap() <= *p; continue;   /* 0x445990 */
        case 272: g_ps->equip.active = d[0]; continue;
        case 273:                                                     /* the stat items held become bonuses: HP + 5 (qword
                                                                       * .rdata 0x52ebe8), STR / DEF + 1 each */
            for (int i = 22; i <= 24; i++)
                while (r->flags[i] > 0) {
                    float *b = &g_ps->bonus[i - 22];
                    *b = xf32((long double)*b + (i == 22 ? 5.0L : 1.0L));
                    r->flags[i]--;
                }
            continue;
        case 274: C->u4950b0(s, d[0], d[1]); continue;
        case 275: C->u495580(s, d[0], d[1], STR(0, d[2])); continue;
        case 276: *r->diff_mul = fq(d); continue;
        case 277: C->u42e4f0(); continue;
        case 278: C->u42e600(); continue;
        case 279: actors_fell(); continue;                            /* 0x42e590 */
        case 290: *(uint8_t *)((uintptr_t)r->menu_flags + (uint32_t)d[0]) = 1; continue;   /* unchecked */
        default: bad_op(1534, 0x80ff0008ul, fn, s->name);
        }
    }
#undef STR
#undef VAR
#undef REWIND
    /* the code's end: the busy counter released (0x490db0 inlined) */
    if (s->lock != -1) {
        int32_t *b = &r->busy[s->lock];
        if (*b > 0) --*b;
        *r->busy_any = (r->busy[0] | r->busy[1]) != 0;
        s->lock = -1;
    }
    goto dead;
end:
    C->u490db0(s);                                                    /* 0x493d54 */
dead:
    ((gobj *)(void *)s)->state |= 2;
    ((gobj *)(void *)s)->flags &= ~0x80u;
}

/* the ported callees (gscr_*.c): adapters where the pointer's types differ from the port's (operands as floats, returns
 * the interpreter drops) */
static const char *pt_490a80(const gscr_file *f, const gmot_ent *e, int32_t i)
{
    return (const char *)xso_ptr(f, (const uint32_t *)(const void *)e, i);
}
static int32_t *pt_490af0(gscript *s, int32_t *flags, uint32_t i) { return (int32_t *)scr_var(s, (uint32_t *)flags, i); }
static void pt_43ecd0(const char *name) { (void)map_objs_load(name); }
static void pt_43f110(const char *name) { (void)map_fx_load(name); }
static void pt_43f2e0(const char *name) { (void)map_sfo(name); }
static void pt_440940(const char *name) { (void)map_scm(name); }
static void pt_4402c0(const char *name) { (void)map_exits_load(name); }
static void pt_43f980(const char *name) { (void)map_sbe(name); }
static void pt_43d540(int32_t a, float b) { lantern_set(a); }
static void pt_43d460(const char *name) { (void)scene_chain(name); }
static void pt_43d410(int32_t a) { (void)set_57a118(a); }
static void pt_446d10(int32_t a, const int32_t *d) { light_dir_set((uint32_t)a, (const float *)(const void *)d); }
static void pt_4458a0(int32_t a, int32_t b, const int32_t *d)
{
    light_amb_set((uint32_t)a, (uint32_t)b, (const float *)(const void *)d);
}
static void pt_490df0(gscript *s, const char *name, int32_t a) { map_goto(name, a); }
static void pt_490db0(gscript *s) { (void)scr_unlock(s); }
static void pt_443e10(int32_t a, int32_t b, float x, float y, float z) { sa_se(a, b, (int32_t)fbits(x), y); }
static void pt_490e20(gscript *s, const int32_t *d, int32_t a, int32_t b) { cam_lerp_to((const float *)(const void *)d, a, b); }
static void pt_490e60(gscript *s, int32_t a, int32_t b) { cam_lerp_back(a, b); }
static void pt_4914a0(gscript *s, const char *name) { xx_banner_by_name(name); }
static void pt_497590(gscript *s, const int32_t *d, uint32_t n, const gmot_ent *e)
{
    wnd_dialog(s, (const uint32_t *)(const void *)d, n, e);
}
static void pt_497490(gscript *s, const int32_t *d, int32_t a, const char *name)
{
    scr_msg(s, (const float *)(const void *)d, a, name);
}
static void pt_496fc0(gscript *s, int32_t a) { scr_shop(a); }
static void pt_496fd0(gscript *s) { scr_menu(); }
static void pt_496fe0(gscript *s, const char *name) { menu_open(name); }
static void pt_4979e0(gscript *s, const char *name, const int32_t *d) { sx_picture(name, (const float *)(const void *)d); }
static void pt_4978c0(gscript *s, const char *name) { sx_fade_out(name); }
static void pt_4978e0(gscript *s, const char *name, const int32_t *d, int32_t a, int32_t b, int32_t c)
{
    pic_move(name, (const float *)(const void *)d, a, b, (uint32_t)c);
}
static void pt_497960(gscript *s, const char *name, const int32_t *d) { sx_colors(name, (const uint32_t *)(const void *)d); }
static void pt_4979a0(gscript *s, const char *name, int32_t a) { pic_order(name, (uint32_t)a); }
static uint8_t pt_490a50(const float *fl) { return (uint8_t)flash_at_target(fl); }
static uint8_t pt_496de0(gscript *s) { return scr_wnd_opening((const gscr *)(const void *)s); }
static uint8_t pt_497470(gscript *s) { return no_window(); }
static uint8_t pt_495400(gscript *s, int32_t a, const int32_t *at, float r)
{
    return sa_near(a, (const float *)(const void *)at, r);
}
static uint8_t pt_495470(gscript *s, int32_t a, const int32_t *at, float r, float h)
{
    return sa_near_cyl(a, (const float *)(const void *)at, r, h);
}
static uint8_t pt_495500(gscript *s, int32_t a, const int32_t *lo, const int32_t *hi)
{
    return scr_actor_in_box(a, (const float *)(const void *)lo, (const float *)(const void *)hi);
}
static uint8_t pt_496e80(gscript *s, int32_t a, int32_t b) { return se_done(a, b); }
static uint8_t pt_491140(gscript *s, const char *name) { return scr_name_free(name); }
static uint8_t pt_494b90(gscript *s, int32_t id) { return (uint8_t)scr_actor_walking(id); }
static uint8_t pt_496660(gscript *s) { return boss_idle(); }
static uint8_t pt_496700(gscript *s) { return sb_idle(); }
static void pt_4952a0(gscript *s, int32_t a, int32_t b, const int32_t *at, float r)
{
    scr_actor_new(a, b, (const float *)(const void *)at, r);
}
static void pt_4947d0(gscript *s, int32_t id) { scr_actor_kill(id); }
static void pt_494900(gscript *s, int32_t id, float yaw) { sa_heading(id, yaw); }
static void pt_494940(gscript *s, int32_t id, int32_t to) { sa_head_to(id, to); }
static void pt_494820(gscript *s, int32_t id, int32_t to) { sa_look_obj(id, to); }
static void pt_494870(gscript *s, int32_t id, const int32_t *at) { sa_look_at(id, (const float *)(const void *)at); }
static void pt_4948b0(gscript *s, int32_t id, float yaw) { sa_look_yaw(id, yaw); }
static void pt_494a70(gscript *s, int32_t id, const int32_t *at, float r, float speed)
{
    sa_walk_to(id, (const float *)(const void *)at, r, speed);
}
static void pt_494c10(gscript *s, int32_t id, int32_t on) { sa_exits(id, on); }
static void pt_4947f0(gscript *s, int32_t id, const char *name) { scr_actor_talk(id, name); }
static void pt_494bd0(gscript *s, int32_t id, int32_t on) { scr_actor_flag10(id, on); }
static void pt_494c50(gscript *s, int32_t id, int32_t a) { sa_motion(id, a); }
static void pt_494cd0(gscript *s, int32_t id, int32_t a, float b) { sa_emotion(id, a, b); }
static void pt_494d00(gscript *s, int32_t id, int32_t a) { scr_actor_flag40(id, a); }
static void pt_494d40(gscript *s, int32_t id, int32_t a, int32_t b) { scr_actor_pose(id, a, (uint32_t)b); }
static void pt_4949a0(gscript *s, int32_t id, float v) { scr_actor_jump(id, v); }
static void pt_494a00(gscript *s, int32_t id, const int32_t *v) { (void)sa_place(id, (const float *)(const void *)v); }
static void pt_494a30(gscript *s, int32_t id, int32_t on) { sa_shadow(id, on); }
static void pt_494d70(gscript *s, int32_t id, int32_t a) { sa_steps(id, a); }
static void pt_494da0(gscript *s, int32_t id, int32_t a) { scr_actor_attack(id, a); }
static void pt_494dd0(gscript *s, int32_t id, int32_t a) { sa_no_hit(id, a); }
static void pt_491190(gscript *s, int32_t a, float b, int32_t c, const int32_t *d)
{
    (void)fx_moving(a, b, (uint32_t)c, (const float *)(const void *)d);
}
static void pt_491240(gscript *s, int32_t a, const int32_t *d, float b) { (void)fx_at(a, (const float *)(const void *)d, b); }
static void pt_4912b0(gscript *s, int32_t a, int32_t b, float c, float d, float e, float g, int32_t h)
{
    sa_effect(a, b, c, d, e, g, h);
}
static void pt_490ed0(gscript *s, int32_t a, int32_t b) { (void)set_5797b0(a, b); }
static void pt_490f00(gscript *s, int32_t a) { cam_force_blend(a); }
static void pt_495b50(gscript *s, const char *name) { scr_mesh_kill(name); }
static void pt_495bb0(gscript *s, const char *name, float a, int32_t b) { scr_mesh_fade(name, a, b); }
static void pt_495c00(gscript *s, const char *name, float a) { scr_mesh_alpha(name, a); }
static void pt_495c20(gscript *s, const char *name, int32_t a, int32_t b, int32_t c) { sm_anim(name, (uint32_t)a, b, c); }
static void pt_494e70(gscript *s, int32_t a, int32_t b) { sa_solid(a, b); }
static void pt_495d70(gscript *s, const char *name, int32_t a) { scr_mesh_coll(name, a); }
static void pt_496590(gscript *s, const char *s1, const char *s2, int32_t a) { (void)sm_node_fx(s1, s2, a); }
static void pt_495cb0(gscript *s, const char *name, const int32_t *d, float a, float b)
{
    scr_mesh_home(name, (const float *)(const void *)d, a, b);
}
static void pt_4967a0(gscript *s, uint32_t n, const int32_t *d) { sb_cmd(n, d); }
static void pt_4951d0(gscript *s, int32_t a, const int32_t *d) { (void)sa_new(a, (const float *)(const void *)d); }
static uint8_t pt_495da0(gscript *s, const char *name) { return scr_mesh_still(name); }
static void pt_495b80(gscript *s, const char *name, int32_t a) { sm_collides(name, a); }
static void pt_494fb0(gscript *s, int32_t a, float b, float c, int32_t d) { sa_fade(a, b, c, (uint32_t)d); }
static void pt_4a4070(gxx *x, const void *rec) { xx_climb_setup(x, (const float *)rec); }
static void pt_4a1f30(gxx *x) { (void)xx_wakes_setup(x); }
static void pt_4a1f90(gxx *x, const void *rec) { xx_s24_setup(x, (const float *)rec); }
static void pt_4a7a30(gxx *x) { (void)xx_mirror_setup(x); }
static void pt_4a1730(gxx *x, const void *rec) { xx_flare_setup(x, (const gxx_flare_spec *)rec); }
static void pt_495d40(gscript *s, int32_t a, int32_t b, const char *name) { scr_mesh_drop(a, b, name); }
static void pt_494e00(gscript *s, int32_t a, const int32_t *p, const int32_t *q, float b)
{
    sa_wander(a, (const float *)(const void *)p, (const float *)(const void *)q, b);
}
static void pt_4504c0(gplayer *p, int32_t place) { (void)pl_reset(p, (uint8_t)place); }
static void pt_494ed0(gscript *s, int32_t a, float b) { scr_actor_turn(a, b); }
static void pt_494ad0(gscript *s, int32_t id, const int32_t *at, float r, float speed)
{
    sa_walk3_to(id, (const float *)(const void *)at, r, speed);
}
static void pt_494ef0(gscript *s, int32_t d0, int32_t d1, int32_t d2, int32_t d3, int32_t d4, int32_t d5, int32_t d6,
                      int32_t d7, int32_t d8, float d9, float d10, float d11, float d12, float d13, int32_t d14, int32_t d15,
                      int32_t d16, float d17, float d18, float d19, float d20, float d21)
{                                                                     /* d3..d8: retail's dword moves, half A's floats */
    (void)sa_shot(d0, d1, d2, bf32(d3), bf32(d4), bf32(d5), bf32(d6), bf32(d7), bf32(d8), d9, d10, d11, d12, d13, d14, d15,
                  d16, d17, d18, d19, d20, d21);
}
static void pt_4979c0(gscript *s, const char *name, float a) { sx_fade_speed(name, a); }
static void pt_495730(gscript *s, int32_t a, const char *s1, const char *s2) { xx_node_sprite(a, s1, s2); }
static void pt_42f310(int32_t a) { pl_level_set((uint32_t)a); }
static void pt_495d10(gscript *s, const char *name, const int32_t *d) { scr_mesh_move(name, (const float *)(const void *)d); }
static void pt_40c2b0(void) { (void)game_cleared(); }
static void pt_495020(gscript *s, int32_t a, int32_t b) { scr_actor_mode400(a, b); }
static void pt_495060(gscript *s, int32_t a, float b) { sa_unk394(a, b); }
static void pt_495650(gscript *s, const char *name) { img_bind(name); }
static void pt_4958c0(int32_t a, const int32_t *d) { sx_sub9(a, (const float *)(const void *)d); }
static void pt_495080(gscript *s, int32_t a) { scr_actor_plain(a); }
static uint8_t pt_494b50(gscript *s, int32_t id) { return sa_alive(id); }
static void pt_4950b0(gscript *s, int32_t a, int32_t b) { sa_tint(a, b); }
static void pt_495580(gscript *s, int32_t a, int32_t b, const char *name) { scr_actor_popup(a, (uint32_t)b, name); }
/* the unported callees: the port's own build constructs no GoScript (gscript.c: PORT-DEBT script-calls), so none runs */
/* PORT-DEBT(svm-calls, stub, 0x42e600): the interpreter's two unported callees — 0x42e600 (funcid 278) and Steam / Galaxy's
 * stats report 0x4c03c0 (155 158 159 229 235 262; rhost: whited out) */
static void no_0(void) {}
gscript_vm_calls g_gscript_vm_calls = {
    .u490a80_0 = pt_490a80, .u490a80_4 = pt_490a80, .u490a80_8 = pt_490a80, .u490a80_c = pt_490a80, .u490a80_10 = pt_490a80,
    .u490af0_0 = pt_490af0, .u490af0_4 = pt_490af0, .u490af0_8 = pt_490af0, .u4c01c0 = ach_hp, .u4c0220 = achv_0,
    .u4c0250 = ach_1, .u4c0280 = achv_2, .u4c02b0 = ach_3, .u4c02e0 = achv_4, .u4c0310 = ach_5, .u4c0340 = achv_6,
    .u4c0390 = achv_7, .u43ecd0 = pt_43ecd0, .u43f110 = pt_43f110, .u43f2e0 = pt_43f2e0, .u440940 = pt_440940,
    .u4402c0 = pt_4402c0, .u43f980 = pt_43f980, .u43d560 = clip_set, .u43d540 = pt_43d540, .u43d460 = pt_43d460,
    .u43d410 = pt_43d410, .u446d10 = pt_446d10, .u4458a0 = pt_4458a0, .u490df0 = pt_490df0, .u491020 = scr_lock,
    .u490db0 = pt_490db0, .u43d430 = bgm_stop, .u443e10 = pt_443e10, .u443340 = gs_fade_out, .u43d450 = music_cmd,
    .u443350 = se_cmd7, .u490e20 = pt_490e20, .u490e60 = pt_490e60, .u4914a0 = pt_4914a0, .u496d90 = wnd_drop,
    .u497190 = wnd_text, .u497590 = pt_497590, .u497490 = pt_497490, .u497770 = scr_ask, .u496eb0 = wnd_choice,
    .u496ee0 = wnd_msg, .u496f90 = scr_wnd_cancel, .u496fc0 = pt_496fc0, .u496fd0 = pt_496fd0, .u496fe0 = pt_496fe0,
    .u4979e0 = pt_4979e0, .u4978c0 = pt_4978c0, .u4978e0 = pt_4978e0, .u497960 = pt_497960, .u4979a0 = pt_4979a0,
    .u490a50 = pt_490a50, .u4973c0 = wnd_wait, .u496de0 = pt_496de0, .u497470 = pt_497470, .u495400 = pt_495400,
    .u495470 = pt_495470, .u495500 = pt_495500, .u496e80 = pt_496e80, .u491140 = pt_491140, .u494b90 = pt_494b90,
    .u496660 = pt_496660, .u496700 = pt_496700, .u4952a0 = pt_4952a0, .u4947d0 = pt_4947d0, .u494900 = pt_494900,
    .u494940 = pt_494940, .u494820 = pt_494820, .u494870 = pt_494870, .u4948b0 = pt_4948b0, .u494a70 = pt_494a70,
    .u494c10 = pt_494c10, .u4947f0 = pt_4947f0, .u494bd0 = pt_494bd0, .u494c50 = pt_494c50, .u494cd0 = pt_494cd0,
    .u494d00 = pt_494d00, .u494d40 = pt_494d40, .u4949a0 = pt_4949a0, .u494a00 = pt_494a00, .u494a30 = pt_494a30,
    .u494d70 = pt_494d70, .u494da0 = pt_494da0, .u494dd0 = pt_494dd0, .u491190 = pt_491190, .u491240 = pt_491240,
    .u4912b0 = pt_4912b0, .u490ed0 = pt_490ed0, .u490f00 = pt_490f00, .u495b50 = pt_495b50, .u495bb0 = pt_495bb0,
    .u495c00 = pt_495c00, .u495c20 = pt_495c20, .u494e70 = pt_494e70, .u495d70 = pt_495d70, .u496590 = pt_496590,
    .u495cb0 = pt_495cb0, .u4967a0 = pt_4967a0, .u4c03c0 = no_0, .u496f60 = scr_wnd_pick, .u43d000 = label_set,
    .u4951d0 = pt_4951d0, .u495da0 = pt_495da0, .u495b80 = pt_495b80, .u494fb0 = pt_494fb0, .u440b30 = map_find,
    .u4a4070 = pt_4a4070, .u4a1f30 = pt_4a1f30, .u4a1f90 = pt_4a1f90, .u4a1ff0 = xx_shade_setup, .u4a7a30 = pt_4a7a30,
    .u4a1730 = pt_4a1730, .u495d40 = pt_495d40, .u494e00 = pt_494e00, .u4504c0 = pt_4504c0, .u44e9c0 = pl_auras_off,
    .u494ed0 = pt_494ed0, .u494ad0 = pt_494ad0, .u494ef0 = pt_494ef0, .u4979c0 = pt_4979c0, .u495730 = pt_495730,
    .u42f310 = pt_42f310, .u42f3e0_0 = sword_level, .u42f3e0_8 = sword_level, .u42f3e0_10 = sword_level, .u495d10 = pt_495d10,
    .u40c2b0 = pt_40c2b0, .u495020 = pt_495020, .u495060 = pt_495060, .u4950e0 = scr_kind_preload, .u495650 = pt_495650,
    .u4958c0 = pt_4958c0, .u495080 = pt_495080, .u494b50 = pt_494b50, .u4950b0 = pt_4950b0, .u495580 = pt_495580,
    .u42e4f0 = scr_warp, .u42e600 = no_0,
    .script_start = script_start, .bgm_play = bgm_play, .map_place = map_place, .ps_update = ps_update, .ps_auras = ps_auras,
    .xx_blood = xx_blood };
