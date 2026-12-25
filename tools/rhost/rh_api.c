/* rh_api.c — --api-log: every distinct call through retail's import table (USER32, GDI32, KERNEL32, WINMM, D3DX …) and through the fake
 * DirectSound / DirectInput objects, with its arguments → api.txt in the run directory. The port calls through the same slots, so
 * retail's list and the port's must be equal (tools/rhost/apicmp.py): the state hash and the D3D stream say nothing about what
 * the game asks Windows for (2026-12-24: the window class' background, BLACK_BRUSH for NULL_BRUSH, in no play's hash).
 *
 * A line: NAME <tab> arguments <tab> count <tab> the first caller (retail's VA; 0 = the port's or the host's code).
 * Arguments: hex; "text" for a pointer to a printable string, fn = code, image = the exe's base, hwnd = a window, ptr = any other pointer (their
 * values are run- and build-dependent);
 * {…} the structure behind a pointer where kPeek knows it. Arguments per name: api_args.inc (from the import libraries' @N; --regen: apicmp.py args).
 * Not wrapped: D3DX's vector / matrix functions (their results are in the state). A name with more than CAP different calls is cut ("+"). */
#ifndef RH_PRODUCT
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rhost.h"

#define CAP 4000
#define MAXID 1024
typedef struct ent { struct ent *next; uint32_t h, id, n, caller; char s[]; } ent;
static struct { const char *name; void *fn; int args, hw; uint32_t distinct, calls; uint32_t seen[64]; } g_id[MAXID];
static int g_nid;
static ent *g_tab[1 << 16];
static uint8_t *g_code, *g_code_top;
static volatile LONG g_lock;

static const struct { const char *name; int n; } kArgs[] = {
#include "api_args.inc"
};
/* structures behind pointers: argument index, dwords (each printed as an argument is) */
static const struct { const char *name; int arg, dwords; } kPeek[] = {
    { "RegisterClassExA", 0, 12 }, { "AdjustWindowRectEx", 0, 4 }, { "AdjustWindowRect", 0, 4 }, { "FillRect", 1, 4 }, { "CreateDIBSection", 1, 10 },
    { "CreateFontIndirectA", 0, 7 }, { "IDirectSound8.CreateSoundBuffer", 1, 9 }, { "IDirectSoundBuffer8.SetFormat", 1, 4 },
    { "IDirectInputDevice8.SetDataFormat", 1, 5 }, { "IDirectInputDevice8.SetProperty", 2, 5 }, { "IDirectSound3DBuffer.SetAllParameters", 1, 16 },
    { "d3d.16", 5, 14 }, { "video.10", 1, 27 }, { "IDirectSound3DListener.SetAllParameters", 1, 16 }, { "ClipCursor", 0, 4 },
};

static int args_of(const char *name)
{
    for (size_t i = 0; i < sizeof kArgs / sizeof *kArgs; i++) if (!strcmp(kArgs[i].name, name)) return kArgs[i].n;
    return -1;
}
static int readable(uint32_t v, uint32_t n)
{
    MEMORY_BASIC_INFORMATION m;
    if (v < 0x10000u || !VirtualQuery((void *)(uintptr_t)v, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    return v + n <= (uint32_t)(uintptr_t)m.BaseAddress + m.RegionSize;
}
static int is_code(uint32_t v)
{
    MEMORY_BASIC_INFORMATION m;
    if (v >= RT_TEXT_LO && v < RT_TEXT_LO + RT_TEXT_SZ) return 1;
    return v >= 0x600000u && VirtualQuery((void *)(uintptr_t)v, &m, sizeof m) && m.Type == MEM_IMAGE && (m.Protect & 0xf0u);
}
static int put(char *b, int n, uint32_t v, int hw)
{
    if (v < 0x10000u || v >= 0xffff0000u) return snprintf(b, n, "%x", v);
    if (v == 0x400000u) return snprintf(b, n, "image");
    if (hw && IsWindow((HWND)(uintptr_t)v)) return snprintf(b, n, "hwnd");           /* (first: its number may also be an address in use) */
    if (is_code(v)) return snprintf(b, n, "fn");
    if (!readable(v, 1)) return snprintf(b, n, "%x", v);
    const uint8_t *s = (const uint8_t *)(uintptr_t)v;
    int k = 0;
    while (k < 160 && readable(v + (uint32_t)k, 1) && s[k] >= 0x20 && s[k] < 0x7f) k++;                    /* (ASCII, three or more: else a buffer's bytes) */
    if (k < 3 || (k < 160 && s[k])) return snprintf(b, n, "ptr");
    const int m = snprintf(b, n, "\"%.*s\"", k, (const char *)s);
    for (int i = 1; i <= k; i++) if (b[i] == '"') b[i] = '\'';                         /* (apicmp.py parts the arguments by the quotes) */
    return m;
}
static void __cdecl rec(const uint32_t *e, uint32_t id)      /* e: the return address, the arguments above it */
{
    const DWORD le = GetLastError();
    const int na = g_id[id].args;
    uint32_t h = 2166136261u ^ id;
    for (int i = 1; i <= na; i++) h = (h ^ e[i]) * 16777619u;
    while (InterlockedExchange(&g_lock, 1)) SwitchToThread();
    if (++g_id[id].calls > 2000 && g_id[id].seen[h & 63] == h) goto out;       /* a hot one, the same raw arguments again */
    g_id[id].seen[h & 63] = h;
    if (g_id[id].distinct >= CAP) goto out;
    char b[4096]; int o = 0;
    for (int i = 1; i <= na && o < 3000; i++) {
        if (i > 1) b[o++] = ' ';
        o += put(b + o, 300, e[i], g_id[id].hw);
        for (size_t k = 0; k < sizeof kPeek / sizeof *kPeek; k++)
            if (kPeek[k].arg == i - 1 && !strcmp(kPeek[k].name, g_id[id].name) && readable(e[i], 4u * (uint32_t)kPeek[k].dwords)) {
                b[o++] = '{';
                for (int d = 0; d < kPeek[k].dwords && o < 3000; d++) { if (d) b[o++] = ' '; o += put(b + o, 300, ((const uint32_t *)(uintptr_t)e[i])[d], g_id[id].hw); }
                b[o++] = '}';
            }
    }
    b[o] = 0;
    for (char *p = b; *p; p++) if (*p == '\t') *p = ' ';
    uint32_t t = 2166136261u ^ (id * 2654435761u);
    for (char *p = b; *p; p++) t = (t ^ (uint8_t)*p) * 16777619u;
    ent **q = &g_tab[(t ^ t >> 16) & 0xffff];
    for (; *q; q = &(*q)->next) if ((*q)->h == t && (*q)->id == id && !strcmp((*q)->s, b)) { (*q)->n++; goto out; }
    ent *x = malloc(sizeof *x + (size_t)o + 1);
    uint32_t rh_scrub_caller(uint32_t ret);
    const uint32_t ra = rh_scrub_caller(e[0]);
    x->next = NULL; x->h = t; x->id = id; x->n = 1; x->caller = ra >= 0x401000u && ra < 0x5f0000u ? ra : 0; strcpy(x->s, b);
    *q = x;
    g_id[id].distinct++;
out:
    g_lock = 0;
    SetLastError(le);
}
static void *thunk(const char *name, void *fn, int args, int hw)
{
    if (g_nid >= MAXID) rh_fatal("api-log: more than %d functions", MAXID);
    if (!g_code) g_code = g_code_top = VirtualAlloc(NULL, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    uint8_t *c = g_code_top, *p = c;
    const uint32_t id = (uint32_t)g_nid;
    g_id[g_nid].name = name; g_id[g_nid].fn = fn; g_id[g_nid].hw = hw; g_id[g_nid++].args = args;
    *p++ = 0x9c; *p++ = 0x60;                                                /* pushfd; pushad */
    *p++ = 0x8d; *p++ = 0x44; *p++ = 0x24; *p++ = 36;                        /* lea eax, [esp + 36]: the return address */
    *p++ = 0x68; memcpy(p, &id, 4); p += 4;                                  /* push id */
    *p++ = 0x50;                                                             /* push eax */
    *p++ = 0xe8; { int32_t r = (int32_t)((uintptr_t)rec - (uintptr_t)(p + 4)); memcpy(p, &r, 4); p += 4; }
    *p++ = 0x83; *p++ = 0xc4; *p++ = 8;                                      /* add esp, 8 */
    *p++ = 0x61; *p++ = 0x9d;                                                /* popad; popfd */
    *p++ = 0xe9; { int32_t r = (int32_t)((uintptr_t)fn - (uintptr_t)(p + 4)); memcpy(p, &r, 4); p += 4; }
    g_code_top = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    return c;
}
/* what a thunk of ours calls (rh_scrub_iat's skip list names the functions themselves) */
void *rh_api_inner(void *f)
{
    if ((uint8_t *)f < g_code || (uint8_t *)f >= g_code_top) return f;
    int32_t r; uint8_t *p = (uint8_t *)f + 23; memcpy(&r, p, 4);
    return p + 4 + r;
}
void rh_api_install(void)
{
    if (!O.api_log) return;
    IMAGE_NT_HEADERS32 *nt = (void *)(0x400000 + ((IMAGE_DOS_HEADER *)0x400000)->e_lfanew);
    IMAGE_IMPORT_DESCRIPTOR *d = (void *)(0x400000 + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    int n = 0, unknown = 0;
    for (; d->Name; d++) {
        IMAGE_THUNK_DATA32 *iat = (void *)(0x400000 + d->FirstThunk);
        IMAGE_THUNK_DATA32 *ilt = (void *)(0x400000 + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        for (; iat->u1.Function; iat++, ilt++) {
            char nb[96];
            if (ilt->u1.Ordinal & IMAGE_ORDINAL_FLAG32) snprintf(nb, sizeof nb, "%s#%u", (const char *)(0x400000 + d->Name), (unsigned)(ilt->u1.Ordinal & 0xffff));
            else snprintf(nb, sizeof nb, "%s", ((IMAGE_IMPORT_BY_NAME *)(0x400000 + ilt->u1.AddressOfData))->Name);
            if (!strncmp(nb, "D3DXMatrix", 10) || !strncmp(nb, "D3DXVec", 7) || !strncmp(nb, "D3DXQuat", 8) || !strncmp(nb, "D3DXPlane", 9)) continue;
            int a = args_of(nb);
            if (a < 0) { rh_log("api-log: %s: number of arguments unknown, calls counted only\n", nb); unknown++; a = 0; }
            iat->u1.Function = (uint32_t)(uintptr_t)thunk(_strdup(nb), (void *)(uintptr_t)iat->u1.Function, a,
                !_stricmp((const char *)(0x400000 + d->Name), "USER32.dll") || !_stricmp((const char *)(0x400000 + d->Name), "IMM32.dll"));
            n++;
        }
    }
    rh_log("api-log: %d import slots wrapped, %d without a known argument count\n", n, unknown);
}
/* a fake COM object's table: `args` = one digit per method, this included ("3114…"); names parted by blanks */
void rh_api_vtbl(const char *iface, void **vt, const char *args, const char *names)
{
    if (!O.api_log) return;
    char *w = _strdup(names), *p = strtok(w, " ");
    for (int i = 0; args[i]; i++, p = p ? strtok(NULL, " ") : NULL) {
        char nb[96]; snprintf(nb, sizeof nb, "%s.%s", iface, p ? p : "?");
        if (vt[i]) vt[i] = thunk(_strdup(nb), vt[i], args[i] - '0', p && !strcmp(p, "SetCooperativeLevel"));
    }
    free(w);
}
/* the same with the arguments besides `this` as numbers, the methods named by their slots (rh_dev_movie.c, rh_dev.c's IDirect3D9) */
void rh_api_table(const char *iface, void **vt, const uint8_t *nargs, int n)
{
    if (!O.api_log) return;
    for (int i = 0; i < n; i++) {
        char nb[96]; snprintf(nb, sizeof nb, "%s.%d", iface, i);
        if (i != 1 && i != 2 && vt[i]) vt[i] = thunk(_strdup(nb), vt[i], 1 + nargs[i], !strcmp(iface, "d3d"));
    }
}
void rh_api_dump(void)
{
    if (!O.api_log) return;
    char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\api.txt", O.rundir);
    FILE *f = fopen(p, "w"); if (!f) return;
    for (int i = 0; i < (1 << 16); i++)
        for (ent *x = g_tab[i]; x; x = x->next) fprintf(f, "%s\t%s\t%u\t%x\n", g_id[x->id].name, x->s, x->n, x->caller);
    for (int i = 0; i < g_nid; i++) if (g_id[i].distinct >= CAP) fprintf(f, "%s\t+\t%u\t0\n", g_id[i].name, g_id[i].calls);
    fclose(f);
    rh_log("api-log: %d functions, written\n", g_nid);
}
#endif
