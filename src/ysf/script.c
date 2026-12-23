/* ysf/script.c — see ysf/script.h. The interpreter is one function as in Ys VI (gscript_vm.c): a case per opcode and funcid, read in the
 * disassembly one by one (the numbers up to 279 are Ys VI's, many bodies are not; 280 on are Felghana's). */
#include "ysf/script.h"
#include <stdio.h>
#include <string.h>
#include "crandom.h"
#include "ysf/sysboot.h"
#include "ysf/sound.h"
#include "ysf/effect.h"
#include "gscr_actor.h"
#include "gmath.h"
#include "genemy_c.h"
#include "gaistep.h"
#include "fild.h"
#include "gacttick.h"
#include "gdamage.h"
#include "geffect.h"
#include "gmotion.h"
#include "gplitem.h"
#include "gscr_env.h"
#include "gscr_scene.h"
#include "gscr_sys.h"
#include "gscr_xx.h"
#include "gsound.h"
#include "gxxnew.h"
#include "pacer.h"
#include "pstats.h"
#include "rinput.h"
#include "rterror.h"
#include "ysf/audio.h"
#include "ysf/gstate.h"
#include "ysf/mesh.h"
#include "ysf/scene.h"
#include "ysf/scrcmd.h"
#include "ysf/scrcmd2.h"
#include "../gscr_wnd.h"
#include "../gscr_win.h"

#define G g_ysvm
#define K g_ysvm_calls
#define F(T, o, off) (*(T *)(void *)((uint8_t *)(o) + (off)))
uint32_t g_yscript_ran[512];                            /* calls per funcid: rhost writes them into its log (`script-ran`) */
#define SRC ".\\object\\go_script.cpp"                 /* .rdata 0x55d13c */
#define PI_F 0x1.921fb6p+1f
ysvm_refs g_ysvm;
ysvm_calls g_ysvm_calls;
static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* YSF_004b6130 (thiscall): the virtual destructor */
void *yscript_delete(gscr *s, int32_t f)
{
    yscript_dtor(s);
    if (f & 1) pool_free(&g_gobj.pool[GP_SCRIPT], s);
    return s;
}

/* YSF_004b6150 (stdcall; Ys VI script_dtor): the lock let go, the image and its handle freed */
void yscript_dtor(gscr *s)
{
    ((gobj *)(void *)s)->vt = G.vt_script;
    yscr_unlock(s);
    gscr_file *f = s->file;
    if (f) {
        if (f->data) {
            K.op_delete_arr(f->data);
            f->data = 0;
        }
        K.op_delete(f);
        s->file = 0;
    }
    ((gobj *)(void *)s)->vt = G.vt_base;
}

static _Noreturn void vm_error(int line, uint32_t hr, const char *what)
{
    char msg[300];
    rt_format(msg, sizeof msg, (int32_t)hr, what, 0);
    rt_throw(line, SRC, msg);
}

/* YSF_004b61e0 (EDX s, ECX args; path, name, n; Ys VI script_setup): the name, the image opened, the arguments */
void yscript_setup(gscr *s, const char *path, const char *name, uint32_t n, const uint32_t *args)
{
    strcpy(s->name, name);
    gscr_file *f = K.op_new(0x10);
    if (f) {
        f->id = -1;
        f->data = 0;
        f->unk_08 = 0;
        f->image = 0;
    }
    s->file = f;
    if (aso_open((aso_file *)(void *)f, path) < 0) vm_error(80, 0x80ff0009u, path);
    if (n > 0x10) vm_error(84, 0x80004005u, path);
    if (n) memcpy(s->args, args, 4 * n);
}

/* YSF_004b63a0 (thiscall): the virtual update */
void yscript_update(gscr *s) { if (!*G.paused && *G.run_on) yscript_run(s); }

static _Noreturn void bad_op(int line, uint32_t hr, uint32_t op, const char *name)
{
    char buf[104 + 0x50];
    snprintf(buf, sizeof buf, "Undefined instruction [%d]%s", (int)op, name);
    vm_error(line, hr, buf);
}

static void *xx_make(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return o ? xx_new(o) : 0;
}
/* a GoXx of a sub of three floats and a number (29 .. 32), set up in line */
static void xx_plain(uint8_t *x, uint16_t sub, const float *at, int32_t v)
{
    F(uint16_t, x, 0x12) = sub;
    g_fxnew.xx_live[sub]++;
    memcpy(x + 0x160, at, 12);
    F(int32_t, x, 0x16c) = v;
}

static float unit(float v) { return v >= 0.0f ? v > 1.0f ? 1.0f : v : 0.0f; }
static float rate_of(int32_t frames) { return frames ? f32(1.0L / (long double)frames) : 1.0f; }
static uint32_t shifted(uint32_t v, int32_t by) { return by < 0 ? v >> ((uint32_t)-by & 31) : v << (by & 31); }

/* how far a wide screen shifts a scrolling shot: (aspect + 1 - 4/3) * m, within 0 .. m */
static long double wide(long double m)
{
    const long double x = (1.0L + *G.aspect_x - x87_rt(0x1.5555555555555p+0)) * m;   /* .rdata 0x5645e8 */
    return x < m ? 0.0L < x ? x : 0.0L : m;
}
static void scroll(float x, float y, float z, int32_t frames)
{
    const float at[3] = { x, y, z };
    ycams_to(at, frames, 0);
}

/* funcid 0: a named event */
static void named(const char *n)
{
    static const struct { const char *name; int32_t id; } ach[] = { { "AnyaQuest", 23 }, { "PikkardQuest", 24 }, { "JadeRing", 25 },
                                                                     { "BeatBerhardt", 29 }, { "BeatBlackPikkard", 30 } };
    const int on = *G.steam_on || *G.galaxy_on;
    for (int i = 0; i < 5; i++)
        if (!strcmp(n, ach[i].name)) {
            void (*const f[5])(int32_t) = { K.ach_anya, K.ach_pikkard, K.ach_ring, K.ach_berhardt, K.ach_black };
            if (on) f[i](ach[i].id);
            return;
        }
    if (!strcmp(n, "EscortChris")) K.ach_chris();
    else if (!strcmp(n, "EscortElena")) K.ach_elena();
    else if (!strcmp(n, "ResetGalbalanHurt")) *G.hurt = 0;
    else if (!strcmp(n, "CheckGalbalanHurt")) {
        if (on && !*G.hurt) K.ach_galbalan(19);
    } else if (!strcmp(n, "JewelCheck")) K.ach_jewels();
    else if (*G.aspect_x == 1.0) return;                              /* "GameEnd", "ResetBossDeaths", "FixScrollElena4", "FixScrollChester1", ..3: nothing */
    else if (!strcmp(n, "FixScrollElena1")) scroll(16.191f, 0.0f, f32(-4.5L - wide(5.0L)), 0);
    else if (!strcmp(n, "FixScrollElena2")) scroll(11.943f, 0.0f, f32((long double)(double)-3.285f - wide(5.0L)), 50);
    else if (!strcmp(n, "FixScrollElena3")) scroll(12.5f, -1.0f, f32((long double)(double)-0.535f - wide(4.0L)), 0);
    else if (!strcmp(n, "FixScrollMcGuire")) scroll(37.0f, 0.0f, f32(wide(4.5L) + 2.5L), 0);
    else if (!strcmp(n, "FixScrollChester2")) scroll(16.5f, f32(0.0L - wide(2.5L)), f32(wide(2.5L) + 2.0L), 150);
    else if (!strcmp(n, "FixScrollGenos")) scroll(f32((long double)(double)-0.327f - wide(15.0L)), 0.0f, -0.16f, 0);
}

static void stats_to_player(void) { if (*G.player) memcpy((uint8_t *)*G.player + 0xd4, G.hp, 60); }

/* YSF_004b63c0 (stdcall; Ys VI script_run, 0x491660): halted, nothing; asleep, a run counted down; else from pc through entry 0 of its file until
 * a yield (95), a sleep (97), an unmet wait (pc back onto it) or an end (opcode 1, funcid 49, the code's end: the lock let go, the script dead) */
void yscript_run(gscr *s)
{
    if (*G.halt) return;
    if (s->wait && --s->wait) return;
    const uint8_t *file = (const uint8_t *)(const void *)s->file;
    const int32_t n = F(const int32_t, F(const uint8_t *const, file, 4), 8);
    const uint8_t *e = F(const uint8_t *const, file, 8);
    int32_t k = 0;
    if (n <= 0) return;                                                /* 0x4b6442 */
    while (F(const int32_t, e, 20 * k))
        if (++k >= n) return;
    e += 20 * k;
    if (!e) return;
    const int32_t *code = (const int32_t *)(const void *)(F(const uint8_t *const, file, 0xc) + F(const int32_t, e, 8));
#define STR(i) ((const char *)xso_ptr(s->file, (const uint32_t *)(const void *)e, d[i]))
#define VAR(i) (*scr_var(s, G.flags, (uint32_t)d[i]))
#define FL(i) (F(const float, d, 4 * (i)))
#define REWIND() do { s->pc -= len + 1; return; } while (0)
#define WAIT(ok) do { if (!(ok)) REWIND(); } while (0); continue
    for (;;) {
        uint32_t pc = s->pc;
        if (pc >= F(const uint32_t, e, 0xc)) break;
        const uint32_t ins = (uint32_t)code[pc], len = ins & 0xfff;
        s->pc = ++pc;
        const int32_t *d = code + pc;
        switch (ins >> 24) {
        case 0: continue;
        case 1: goto end;
        case 2: break;
        case 3: case 11: s->pc = (uint32_t)d[0]; continue;
        case 4: s->pc = pc + 1; continue;
        case 5: s->pc = s->reg < 0 ? (uint32_t)d[0] : pc + 1; continue;
        case 6: s->pc = s->reg == 0 ? (uint32_t)d[0] : pc + 1; continue;
        case 7: s->pc = s->reg <= 0 ? (uint32_t)d[0] : pc + 1; continue;
        case 8: s->pc = s->reg > 0 ? (uint32_t)d[0] : pc + 1; continue;
        case 9: s->pc = s->reg != 0 ? (uint32_t)d[0] : pc + 1; continue;
        case 10: s->pc = s->reg >= 0 ? (uint32_t)d[0] : pc + 1; continue;
        case 12: s->reg = 0; continue;
        case 14: s->reg = d[0]; s->pc = pc + 1; continue;
        case 15: s->reg = (int32_t)((uint32_t)s->reg + (uint32_t)d[0]); s->pc = pc + 1; continue;
        case 16: s->reg = (int32_t)((uint32_t)s->reg - (uint32_t)d[0]); s->pc = pc + 1; continue;
        case 17: s->reg &= d[0]; s->pc = pc + 1; continue;
        case 18: s->reg |= d[0]; s->pc = pc + 1; continue;
        case 19: s->reg ^= d[0]; s->pc = pc + 1; continue;
        default: bad_op(1934, 0x80004005u, ins >> 24, s->name);
        }
        s->pc = pc + len;
        const uint32_t fn = (ins >> 12) & 0xfff;
        g_yscript_ran[fn & 511]++;
        gobj *m;
        void *x;
        uint32_t *p, v;
        switch (fn) {
        case 0: {
            char name[0x2804];                                        /* retail's, unbounded */
            strcpy(name, STR(0));
            named(name);
            continue;
        }
        case 38: if (*G.new_game > 0) G.equip[0] = d[0]; continue;
        case 39: {
            uint8_t *r = *G.maps + 0xe8 * *G.map;
            F(int16_t, r, 0xe2) = (int16_t)(int32_t)FL(0);
            F(int16_t, r, 0xe4) = (int16_t)(int32_t)FL(1);
            continue;
        }
        case 40: ymap_objs(STR(0)); continue;
        case 41: ymap_fx(STR(0)); continue;
        case 42: ymap_fog(STR(0)); continue;
        case 43: ymap_cams(STR(0)); continue;
        case 44: ymap_exits(STR(0)); continue;
        case 45: ymap_actors(STR(0)); continue;
        case 46: ymap_sbe(STR(0)); continue;
        case 47: yclip_set(FL(0), FL(1)); continue;
        case 48: if (d[0] == 1) *G.fog_dim = 1; continue;
        case 49: yscene_chain(STR(0)); goto end;
        case 51: ysa_coll80(d[0], d[1]); continue;
        case 52: if (d[0] != -1) *G.bgm_kept = d[0]; continue;
        case 53: light_dir_set((uint32_t)d[0], &FL(1)); continue;
        case 54: light_amb_set((uint32_t)d[0], (uint32_t)d[1], &FL(2)); continue;
        case 55: yscript_start(STR(0), 0, len - 1, (const uint32_t *)d + 1, 0); continue;
        case 56: ymap_goto(STR(0)); continue;
        case 57: yscr_lock(s, d[0]); continue;
        case 58: yscr_unlock(s); continue;
        case 59: case 140: case 259: case 273: case 277: case 278: continue;
        case 60: ybgm_play(d[0], 1); continue;
        case 61: ybgm_stop(d[0]); continue;
        case 62: gs_play(d[0], d[1]); continue;
        case 63: gs_play_at(d[0], &FL(1)); continue;
        case 64: ysa_se(d[0], d[1]); continue;
        case 65: yse_fade(d[0], d[1]); continue;
        case 66: if (*G.play_bgm) ymusic_volume(d[0], d[1]); continue;
        case 67: if (*G.play_effect) ybank_volume(d[0], d[1], d[2]); continue;
        case 68: ycams_to(&FL(0), d[3], d[4]); continue;
        case 69: ycams_back(rate_of(d[0]), d[1]); continue;
        case 70: G.flash[0] = unit(FL(0)); continue;
        case 71: G.flash[1] = unit(FL(0)); continue;
        case 72:
            F(uint32_t, G.flash, 12) = (uint32_t)d[0] & 0xffffffu;
            F(uint32_t, G.flash, 16) = (uint32_t)d[1] & 0xffffffu;
            continue;
        case 73: *G.fade_key = d[0] ? 0x01000001u : 0x09000000u; continue;
        case 74: G.flash[2] = f32(1.0L / fild_u32((uint32_t)d[0])); continue;
        case 75: {
            G.goal[0] = FL(0);
            G.goal[1] = FL(1);
            if (G.goal[0] == 0.0f) continue;
            *G.goal_on = 1;
            const char *to = STR(2);
            if (!to) continue;
            *G.goal_done = 0;
            ymap_goto(to);
            continue;
        }
        case 76: G.p258[0] = FL(0); G.p258[1] = FL(1); continue;
        case 77: G.p274[0] = FL(0); G.p274[1] = FL(1); G.p274[2] = FL(2); *G.p28c = d[3]; continue;
        case 78: ysm_408(STR(0), FL(1), FL(2), FL(3)); continue;
        case 79: ypic_show(STR(0)); continue;
        case 80: ywnd_drop(s); yvoice_stop(200); continue;
        case 81: yvoice_stop(200); ywnd_text(s, d[0], d[1], STR(2), STR(3)); continue;
        case 82: ywnd_dialog(s, (const uint32_t *)d, len, (const uint32_t *)(const void *)e); continue;
        case 83: yscr_msg(s, &FL(0), d[2], STR(3)); continue;
        case 84: yscr_ask(s); continue;
        case 85: if (gobj_cls(s->wnd) == 0x15) dialog_entry((rdialog *)(void *)s->wnd, STR(0), STR(1)); continue;
        case 86: ywnd_msg(s, STR(0)); continue;
        case 87: yshop_toggle(d[0]); continue;
        case 88: ypause_toggle(0); continue;
        case 89: strcpy(G.place, STR(0)); ypause_toggle(1); continue;
        case 90: ypic_new(STR(0), (const uint32_t *)d + 1); continue;
        case 91: if ((x = pic_find(STR(0)))) F(uint32_t, x, 0x1c0) = 1; continue;
        case 92: ypic_move(STR(0), (const uint32_t *)d + 1, d[3], (uint32_t)d[4], (uint32_t)d[5]); continue;
        case 93: ypic_colors(STR(0), (const uint32_t *)d + 1); continue;
        case 94: if ((x = pic_find(STR(0)))) F(int32_t, x, 0x1e0) = d[1]; continue;
        case 95: return;
        case 96: WAIT((uint8_t)flash_at_target(G.flash));
        case 97:
            s->wait = d[0] - 1;
            if (*G.pic_hold > 0) s->wait = *G.pic_hold - 1;
            *G.pic_hold = 0;
            if (s->wait < 0) s->wait = 0;
            return;
        case 98: WAIT(ywnd_wait(s));
        case 99: WAIT(ywnd_opening(s));
        case 100: WAIT(no_window());
        case 101: WAIT(ysa_near(d[0], &FL(1), FL(4)));
        case 102: WAIT(ysa_near2(d[0], &FL(1), FL(4), FL(5)));
        case 103: WAIT(ysa_in_box(d[0], &FL(4), &FL(1)));
        case 104: WAIT(yse_idle(d[1], d[0]));
        case 105: WAIT(yscr_idle(STR(0)));
        case 106: WAIT(!ysa_walking(d[0]));
        case 107: WAIT((uint32_t)d[1] == VAR(0));
        case 108: WAIT(yboss_done());
        case 109: WAIT(yboss_still());
        case 110: ysa_new(d[1], d[0], &FL(2), FL(5)); continue;
        case 111: ysa_kill(d[0]); continue;
        case 112: ysa_yaw(d[0], FL(1)); continue;
        case 113: ysa_face(d[0], d[1]); continue;
        case 114: ysa_look_at(d[0], d[1]); continue;
        case 115: ysa_look_pt(d[0], (const uint32_t *)d + 1); continue;
        case 116: ysa_look_yaw(d[0], FL(1)); continue;
        case 117: s->reg = ysa_near(d[0], &FL(1), FL(4)); continue;
        case 118: s->reg = ysa_near2(d[0], &FL(1), FL(4), FL(5)); continue;
        case 119: s->reg = ysa_in_box(d[0], &FL(4), &FL(1)); continue;
        case 120: s->reg = ysa_walking(d[0]); continue;
        case 121: ysa_walk_to(d[0], (const uint32_t *)d + 1, FL(3), FL(4)); continue;
        case 122: ysa_exits(d[0], d[1]); continue;
        case 123: ysa_name(d[0], STR(1)); continue;
        case 124: ysa_flag10(d[0], d[1]); continue;
        case 125: ysa_motion(d[0], d[1]); continue;
        case 126: ysa_blend(d[0], d[1], FL(2)); continue;
        case 127: ysa_flag40(d[0], d[1]); continue;
        case 128: ysa_entry(d[0], d[1], d[2]); continue;
        case 129: ysa_jump(d[0], FL(1)); continue;
        case 130: ysa_place(d[0], &FL(1)); continue;
        case 131: ysa_shadow(d[0], d[1]); continue;
        case 132: ysa_5ba(d[0], d[1]); continue;
        case 133: ysa_6b0(d[0]); continue;
        case 134: ysa_no_hit(d[0], d[1]); continue;
        case 135: yfx_put(d[0], &FL(3), FL(1), (uint32_t)d[2]); continue;
        case 136: yfx_turned(d[0], &FL(1), FL(4), FL(5)); continue;
        case 137: ysa_fx(d[1], d[0], FL(2), FL(3), FL(4), FL(5), d[6]); continue;
        case 138: *G.cam_rate = rate_of(d[1]); *G.cam_blend = d[0]; continue;
        case 139: ycam_force(d[0]); continue;
        case 141:
            if (!(m = ymesh_find(STR(0)))) continue;
            m->state |= 2;
            m->flags &= ~0x80u;
            continue;
        case 142: ysm_fade(STR(0), FL(1), d[2]); continue;
        case 143: if ((m = ymesh_find(STR(0)))) F(float, m, 0x384) = FL(1); continue;
        case 144: ysm_anim(STR(0), (uint32_t)d[1], d[2], 0); continue;
        case 145: ysa_solid(d[0], d[1]); continue;
        case 146:
            if (!(m = ymesh_find(STR(0)))) continue;
            F(float, m, 0x418) = FL(2);
            F(uint8_t, m, 0x2bd) = d[1] != 0;
            continue;
        case 147: ysm_node_fx(STR(0), STR(1), d[2]); continue;
        case 148: ysm_hit(STR(0), (int32_t)(uintptr_t)(d + 1), FL(4), FL(5)); continue;
        case 149: yboss_cmd(d, len); continue;
        case 150: s->reg = (uint32_t)d[1] == VAR(0); continue;
        case 151: v = VAR(1); s->reg = v == VAR(0); continue;
        case 152: s->reg = mot_cmp((int32_t)VAR(0), (uint32_t)d[1], d[2]); continue;
        case 153: v = VAR(2); s->reg = mot_cmp((int32_t)VAR(0), (uint32_t)d[1], (int32_t)v); continue;
        case 154: s->reg = mot_cmp((int32_t)VAR(0), (uint32_t)d[1], s->reg); continue;
        case 155: VAR(0) = (uint32_t)d[1]; continue;
        case 156: v = VAR(1); VAR(0) = v; continue;
        case 157: VAR(0) = (uint32_t)s->reg; continue;
        case 158: VAR(0) += (uint32_t)d[1]; continue;
        case 159: v = VAR(1); VAR(0) += v; continue;
        case 160: VAR(0) -= (uint32_t)d[1]; continue;
        case 161: v = VAR(1); VAR(0) -= v; continue;
        case 162: VAR(0) *= (uint32_t)d[1]; continue;
        case 163: v = VAR(1); VAR(0) *= v; continue;
        case 164:
            if (!d[1]) vm_error(762, 0x80004005u, "FUNCID_FLAG_DIVINT: divide by 0");
            VAR(0) /= (uint32_t)d[1];
            continue;
        case 165:
            if (!(v = VAR(1))) vm_error(771, 0x80004005u, "FUNCID_FLAG_DIVFLAG: divide by 0");
            p = &VAR(0);
            *p = (uint32_t)((int32_t)*p / (int32_t)v);
            continue;
        case 166:
            if (!d[1]) vm_error(780, 0x80004005u, "FUNCID_FLAG_MODINT: divide by 0");
            VAR(0) %= (uint32_t)d[1];
            continue;
        case 167:
            if (!(v = VAR(1))) vm_error(789, 0x80004005u, "FUNCID_FLAG_MODFLAG: divide by 0");
            p = &VAR(0);
            *p = (uint32_t)((int32_t)*p % (int32_t)v);
            continue;
        case 168: VAR(0) &= (uint32_t)d[1]; continue;
        case 169: v = VAR(1); VAR(0) &= v; continue;
        case 170: VAR(0) |= (uint32_t)d[1]; continue;
        case 171: v = VAR(1); VAR(0) |= v; continue;
        case 172: VAR(0) ^= (uint32_t)d[1]; continue;
        case 173: v = VAR(1); VAR(0) ^= v; continue;
        case 174: v = shifted(VAR(1), d[2]); VAR(0) &= v; continue;
        case 175: v = shifted(VAR(1), d[2]); VAR(0) |= v; continue;
        case 176: v = shifted(VAR(1), d[2]); VAR(0) ^= v; continue;
        case 177: VAR(0) = 0; continue;
        case 178: p = &VAR(0); *p = ~*p; continue;
        case 179: p = &VAR(0); *p = 0u - *p; continue;
        case 180: p = &VAR(0); *p *= *p; continue;
        case 181: p = &VAR(0); *p = shifted(*p, d[1]); continue;
        case 182: s->reg = *G.ta_unset == 0; continue;
        case 183: s->reg = yitem_worn(d[0]); continue;
        case 184: case 185: s->reg = (uint32_t)s->reg == VAR(0); continue;
        case 186: s->reg = mot_cmp(s->reg, (uint32_t)d[0], d[1]); continue;
        case 187: s->reg = mot_cmp(s->reg, (uint32_t)d[0], (int32_t)VAR(1)); continue;
        case 188: s->reg = d[0]; continue;
        case 189: s->reg = (int32_t)VAR(0); continue;
        case 190: s->reg = (int32_t)((uint32_t)s->reg + (uint32_t)d[0]); continue;
        case 191: s->reg = (int32_t)((uint32_t)s->reg + VAR(0)); continue;
        case 192: s->reg = (int32_t)((uint32_t)s->reg - (uint32_t)d[0]); continue;
        case 193: s->reg = (int32_t)((uint32_t)s->reg - VAR(0)); continue;
        case 194: s->reg = (int32_t)((uint32_t)s->reg * (uint32_t)d[0]); continue;
        case 195: s->reg = (int32_t)((uint32_t)s->reg * VAR(0)); continue;
        case 196:
            if (!d[0]) vm_error(914, 0x80004005u, "FUNCID_REG_DIVINT: divide by 0");
            s->reg = (int32_t)((uint32_t)s->reg / (uint32_t)d[0]);
            continue;
        case 197:                                                     /* 197, 199: quirk: the variable's number is checked, not its value */
            if (!d[0]) vm_error(923, 0x80004005u, "FUNCID_REG_DIVFLAG: divide by 0");
            s->reg /= (int32_t)VAR(0);
            continue;
        case 198:
            if (!d[0]) vm_error(932, 0x80004005u, "FUNCID_REG_MODINT: divide by 0");
            s->reg = (int32_t)((uint32_t)s->reg % (uint32_t)d[0]);
            continue;
        case 199:
            if (!d[0]) vm_error(941, 0x80004005u, "FUNCID_REG_MODFLAG: divide by 0");
            s->reg %= (int32_t)VAR(0);
            continue;
        case 200: s->reg &= d[0]; continue;
        case 201: s->reg &= (int32_t)VAR(0); continue;
        case 202: s->reg |= d[0]; continue;
        case 203: s->reg |= (int32_t)VAR(0); continue;
        case 204: s->reg ^= d[0]; continue;
        case 205: s->reg ^= (int32_t)VAR(0); continue;
        case 206: s->reg &= (int32_t)shifted(VAR(0), d[1]); continue;
        case 207: s->reg |= (int32_t)shifted(VAR(0), d[1]); continue;
        case 208: s->reg ^= (int32_t)shifted(VAR(0), d[1]); continue;
        case 209: s->reg = 0; continue;
        case 210: s->reg = ~s->reg; continue;
        case 211: s->reg = (int32_t)(0u - (uint32_t)s->reg); continue;
        case 212: s->reg = (int32_t)((uint32_t)s->reg * (uint32_t)s->reg); continue;
        case 213: s->reg = (int32_t)shifted((uint32_t)s->reg, d[0]); continue;
        case 214: v = VAR(1); s->reg = (int32_t)(VAR(0) & v); continue;
        case 215: v = VAR(1); s->reg = (int32_t)(VAR(0) | v); continue;
        case 216: v = (uint32_t)d[3] == VAR(2); s->reg = (int32_t)(((uint32_t)d[1] == VAR(0)) & v); continue;
        case 217: v = (uint32_t)d[3] == VAR(2); s->reg = (int32_t)(((uint32_t)d[1] == VAR(0)) | v); continue;
        case 218: if (gobj_cls(s->wnd) == 0x15) dialog_pick_label((rdialog *)(void *)s->wnd); continue;
        case 219: strcpy(G.label, STR(0)); continue;
        case 220: ysa_new_1(d[0], &FL(1)); continue;
        case 221: WAIT(ysm_still(STR(0)));
        case 222: if ((m = ymesh_find(STR(0)))) F(uint8_t, m, 0x2bc) = d[1] != 0; continue;
        case 223: ysa_ramp(d[0], (uint32_t)d[3], FL(1), FL(2)); continue;
        case 224: {
            const char *l = STR(0);
            if (gobj_cls(s->wnd) == 0x15) dialog_cancel_label((rdialog *)(void *)s->wnd, l);
            continue;
        }
        case 225: *G.tint_on = d[0] != 0; if (*G.tint_on) *G.tint = d[1]; continue;
        case 226: {
            s->reg = 0;
            const void *r = map_find(STR(0), 1);
            if (r && F(const uint16_t, r, 0) == *G.title_map) s->reg = 1;
            continue;
        }
        case 227: {                                                   /* a light: three colours of a dword each */
            if (!(x = xx_make())) continue;
            uint32_t rec[19];
            memset(rec, 0, sizeof rec);
            memcpy((uint8_t *)x + 0x50, d + 1, 12);
            rec[17] = (uint32_t)d[0];
            for (int i = 0; i < 3; i++)
                for (int c = 0; c < 3; c++) F(float, rec, 12 * i + 4 * c) = G.byte_f[(uint32_t)d[4 + i] >> (16 - 8 * c) & 0xff];
            memcpy(rec + 9, d + 7, 32);                               /* +0x24 .. +0x43: d[7] .. d[14] */
            rec[18] = (uint32_t)d[15];
            yxx_light_init(x, rec);
            continue;
        }
        case 228: G.p2bc[1] = FL(0); G.p2bc[2] = FL(1); G.p2bc[0] = FL(2); *G.p2c8 = d[3]; continue;
        case 229: if ((m = ymesh_find(STR(2)))) K.item_drop(d[0], d[1], &F(float, m, 0x50)); continue;
        case 230: ysa_wander(d[0], &FL(3), &FL(1), FL(5)); continue;
        case 231: ysa_flag2000040(d[0], d[1]); continue;
        case 232:
            if (!hp_add(999.0f)) continue;
            hp_hud();
            *G.dirty |= 0x75u;
            ps_update();
            if (*G.player) pl_reset(*G.player, 0);
            continue;
        case 233:
            if (d[0]) {
                K.free_pl1();
                K.free_pl2();
            } else {
                K.auras_off();
                K.lock_pl();
            }
            continue;
        case 234: ysa_484(d[0], FL(1)); continue;
        case 235: case 299: {
            const int32_t id = d[0];
            const float at[3] = { FL(1), FL(2), FL(3) };
            if (fn == 235) K.items1(&id, 1, 624, 1, 0, 0, 28, at, 0.9f, 0.0f, 0.01f, 0.045f, 0.04f, 0.065f, -PI_F, PI_F, 0);
            else K.items2(&id, 1, 624, 1, 2, 1, 29, at, 0.9f, 0.0f, 0.01f, 0.045f, 0.04f, 0.065f, -PI_F, PI_F, 0);
            continue;
        }
        case 236: ysa_walk3_to(d[0], (const uint32_t *)d + 1, FL(4), FL(5)); continue;
        case 237: ysa_shot(d[0], (const uint32_t *)d + 1); continue;
        case 238: if ((x = pic_find(STR(0)))) F(float, x, 0x1f8) = FL(1); continue;
        case 239: ysa_held(d[0], STR(1), STR(2)); continue;
        case 240: pl_level_set((uint32_t)d[0]); G.hp[1] = f32(G.hp[0]); stats_to_player(); continue;
        case 241: G.level[d[0]] = d[1]; *G.dirty |= 0x10u; ps_update(); stats_to_player(); continue;
        case 242: gold_add(d[0]); continue;
        case 243: G.equip[d[0]] = d[1]; continue;
        case 244: if ((m = ymesh_find(STR(0)))) memcpy((uint8_t *)m + 0x50, d + 1, 12); continue;
        case 245: s->reg = strcmp((const char *)*G.maps + 0xe8 * *G.map + 132, "") != 0; continue;
        case 246: ymap_goto(G.starts[*G.start]); continue;
        case 247: K.items3(G.gems, 10, 49, 10, 2, 1, 0, &FL(0), 1.0f, 0.45f, 0.02f, 0.09f, 0.04f, 0.09f, -PI_F, PI_F, 0); continue;
        case 248: K.blood(&FL(0), 5, 0xff550a00u, 24, 1.3f, 1.8f, 1.25f, 1, 0); continue;
        case 249: s->reg = (random_u32() >> 17) % 100u < (uint32_t)d[0]; continue;
        case 250: if ((x = xx_make())) { float r[11]; memcpy(r, d, sizeof r); K.xx_climb(x, r); } continue;
        case 251: if ((x = xx_make())) K.xx_wakes(x); continue;
        case 252: ycheckpoint(); continue;
        case 253: ysm_anim(STR(0), (uint32_t)d[1], d[2], d[3]); continue;
        case 254: ysa_mode400(d[0], d[1]); continue;
        case 255: ysa_3a4(d[0], FL(1)); continue;
        case 256: {
            if (!(x = xx_make())) continue;
            float r[11];
            memcpy(r, d + 3, 32);
            memcpy(r + 8, d, 12);
            K.xx_s24(x, r);
            continue;
        }
        case 257: if ((x = xx_make())) K.xx_shade(x, STR(0)); continue;
        case 258: if ((x = xx_make())) K.xx_s26(x); continue;
        case 260: WAIT((int32_t)pacer_elapsed_ms() >= d[0]);
        case 261: {
            if (!(x = xx_make())) continue;
            gxx_flare_spec r = { .frames = (uint32_t)d[6], .occl = 1 };
            memcpy(r.pos, d, 12);
            memcpy(r.vel, d + 3, 12);
            K.xx_flare(x, &r);
            continue;
        }
        case 262: s->reg = ysm_in_box(STR(0), FL(1), FL(2), FL(3), FL(4), FL(5), FL(6)); continue;
        case 263: yfx_preload(d[0]); continue;
        case 264: memcpy(G.clamp, d, 16); continue;
        case 265: yscr_preload(d[0]); continue;
        case 266: rumble_play(d[0]); continue;
        case 267: yimg_bind(STR(0)); continue;
        case 268: yxx_sub9((const uint32_t *)d + 1, d[0]); continue;
        case 269: ysa_vanish(d[0]); continue;
        case 270: s->reg = ysa_alive(d[0]); continue;
        case 271: v = VAR(0); s->reg = G.by_difficulty[*G.difficulty] <= (int32_t)v; continue;
        case 272: G.equip[1] = d[0]; continue;
        case 274: ysa_tint(d[0], d[1]); continue;
        case 275: ysa_popup(d[0], (uint32_t)d[1], STR(2)); continue;
        case 276: *G.dmg_mul = FL(0); continue;
        case 279: actors_fell(); continue;
        case 280: WAIT(ysm_dead(STR(0)));
        case 281: ysky_layer((uint32_t)d[0], (uint32_t)d[1], FL(3), FL(4), FL(5), FL(6), FL(7), FL(8)); continue;
        case 282: if ((x = xx_make())) xx_plain(x, 29, (*G.player)->pos, d[0]); continue;
        case 283: {
            if (!(x = xx_make())) continue;
            uint32_t r[6];
            memcpy(r, (uint8_t *)s + 0x50, 12);                       /* the script's own place */
            r[3] = (uint32_t)d[1];
            r[4] = (uint32_t)d[0];
            r[5] = (uint32_t)d[2];
            K.xx_283(x, r);
            continue;
        }
        case 284: {
            const float zero[3] = { 0.0f, 0.0f, 0.0f };
            if ((x = xx_make())) xx_plain(x, 30, *G.player ? (*G.player)->pos : zero, d[0]);
            continue;
        }
        case 285: memcpy(G.p260, d, 12); continue;
        case 286: if ((m = ymesh_find(STR(0)))) F(float, m, 0xd8) = F(float, m, 0x390) = FL(1); continue;
        case 287: WAIT(ysm_near(STR(0), FL(1)));
        case 288: s->reg = ysm_near(STR(0), FL(1)); continue;
        case 289: ysa_yaw_cam(d[0], FL(1)); continue;
        case 290: G.f_c90[d[0]] = 1; continue;
        case 291: if ((x = xx_make())) xx_plain(x, 31, (*G.player)->pos, d[0]); continue;
        case 292: if ((x = xx_make())) xx_plain(x, 32, (*G.player)->pos, d[0]); continue;
        case 293: if ((x = xx_make())) { uint32_t r[6]; memcpy(r, d, sizeof r); K.xx_293(x, r); } continue;
        case 294: G.f_450[d[0]] = 1; continue;
        case 295: ysa_color(d[0], (const uint32_t *)d + 1); continue;
        case 296: G.killed[24 * d[0]] = 1; K.ach_kills(); continue;
        case 297: ysm_pickup(STR(0), d[1], d[2]); continue;
        case 298: if ((x = xx_make())) K.xx_298(x, d[0], 0.0f, 0.0f, 0.0f); continue;
        case 300: yvoice_say(STR(0), d[1]); continue;
        case 301: yvoice_stop((uint32_t)d[0]); continue;
        default: bad_op(1822, 0x80ff0008u, fn, s->name);
        }
    }
end:
    yscr_unlock(s);
    ((gobj *)(void *)s)->state |= 2;
    ((gobj *)(void *)s)->flags &= ~0x80u;
}
