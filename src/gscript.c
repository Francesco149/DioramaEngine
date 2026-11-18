/* gscript.c — starting a script. See gscript.h. */
#include "gscript.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "gload.h"
#include "gobj.h"
#include "gscript_vm.h"
#include "mbcs.h"
#include "nnk.h"
#include "unpack.h"

/* PORT-DEBT(script-calls, stub, 0x490b30): GoScript's constructor and set-up (0x490bf0) are not ported — the port's own
 * build starts no script (no object: the interpreter, gscript_vm.c, has nothing to run) */
static void *no_new(void *o) { return 0; }
static void no_init(void *o, const char *p, const char *n, int32_t a, int32_t b) {}
static void run_port(void *o) { if (o) script_run(o); }
/* PORT-DEBT(script-missing, stub, 0x43ea52): a missing script throws RuntimeError in retail (its handler up the stack);
 * the port returns no script */
static void no_missing(const char *p) {}
gscript_calls g_gscript_calls = { no_new, no_init, run_port, no_missing };

const char *const gscript_alias[GSCRIPT_ALIASES][2] = {
    { "\\x1_Move", "Adol_Move" }, { "\\x1Sleep", "AdolSleep" }, { "Stop\\x1", "StopAdol" }, { "\\x1BeCarryed", "AdolBeCarryed" },
    { "After\\x1WakeUp", "AfterAdolWakeUp" }, { "Run\\x1", "RunAdol" }, { "Walk\\x1", "WalkAdol" }, { "\\x1_Back", "Adol_Back" },
    { "\\x1_Back_1", "Adol_Back_1" }, { "\\x1_Back_2", "Adol_Back_2" }, { "\\x1_Back_3", "Adol_Back_3" },
    { "\\x1_Move1", "Adol_Move1" }, { "\\x1_Move2", "Adol_Move2" }, { "\\x1Awaken", "AdolAwaken" },
    { "\\x1LookAround", "AdolSurprise" }, { "Battle_\\x1", "Battle_Adol" }, { "Fallen\\x1", "FallenAdol" },
    { "GoodBy_\\x1", "GoodBy_Adol" }, { "kyodoru\\x1", "kyodoruAdol" }, { "Move_\\x1", "Move_Adol" },
    { "Move_\\x1_1", "Move_Adol_1" }, { "Move_\\x1_2", "Move_Adol_2" }, { "Move_\\x1_3", "Move_Adol_3" },
    { "Move_\\x1_5", "Move_Adol_5" }, { "Stop_\\x1", "Stop_Adol" }, { "Stop_\\x1_1", "Stop_Adol_1" },
    { "Stop_\\x1_2", "Stop_Adol_2" }, { "Stop_\\x1_3", "Stop_Adol_3" },
    { "Stop\\x1", "StopAdol" },           /* checked a second time (never matches: the third did) */
    { "Stop\\x1_2", "StopAdol_2" }, { "TalkDummy\\x1", "TalkDummyAdol" } };
const uint32_t gscript_alias_va[GSCRIPT_ALIASES][2] = {
    { 0x530448u, 0x53043cu }, { 0x530430u, 0x530424u }, { 0x53041cu, 0x530410u }, { 0x530400u, 0x5303f0u }, { 0x5303e0u, 0x5303d0u },
    { 0x5303c8u, 0x5303c0u }, { 0x5303b8u, 0x5303acu }, { 0x5303a0u, 0x530394u }, { 0x530388u, 0x53037cu }, { 0x530370u, 0x530364u },
    { 0x530358u, 0x53034cu }, { 0x530340u, 0x530334u }, { 0x530328u, 0x53031cu }, { 0x530310u, 0x530304u }, { 0x5302f4u, 0x5302e4u },
    { 0x5302d8u, 0x5302ccu }, { 0x5302c0u, 0x5302b4u }, { 0x5302a8u, 0x53029cu }, { 0x530290u, 0x530284u }, { 0x530278u, 0x53026cu },
    { 0x530260u, 0x530254u }, { 0x530248u, 0x53023cu }, { 0x530230u, 0x530224u }, { 0x530218u, 0x53020cu }, { 0x530200u, 0x5301f4u },
    { 0x5301e8u, 0x5301dcu }, { 0x5301d0u, 0x5301c4u }, { 0x5301b8u, 0x5301acu }, { 0x53041cu, 0x530410u }, { 0x5301a0u, 0x530194u },
    { 0x530184u, 0x530174u } };

/* FUN_0043e070: `name` (a5: `name` is the path itself); `quiet` (a2) a missing file returns 0 instead of throwing; a, b to
 * the set-up. Returns the GoScript (0: running already, or missing) */
void *script_start(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw)
{
    const gscript_calls *c = &g_gscript_calls;
    char alias[255 + 1];                                              /* retail's [esp+0x41c] (String1) */
    strcpy(alias, name);
    for (int k = 0; k < GSCRIPT_ALIASES; k++)
        if (!crt_stricmp(alias, gscript_alias[k][0])) { strcpy(alias, gscript_alias[k][1]); break; }
    const gpool *sp = &g_gobj.pool[GP_SCRIPT];
    const uint32_t n = sp->n;
    for (uint32_t i = 0; i < n; i++) {
        const char *running = (const char *)sp->live[i] + 0x164;     /* GoScript's name */
        if (!crt_stricmp(running, alias) || !crt_stricmp(running, name)) return 0;
    }
    char path[264 + 256], packed[264 + 256];                          /* retail's 264 each (unbounded sprintf) */
    if (!raw) {
        sprintf(path, "data\\map\\%s%s", (const char *)*g_gmapload.maps + 0xe8 * g_gload.visit->map + 4, alias);   /* .rdata 0x52dca8 */
        if (!mbcs_rchr((const unsigned char *)path, '.')) strcat(path, ".xso");   /* 0x5300ec */
    } else strcpy(path, name);
    path_z(packed, path);                                             /* 0x4c36d0 */
    if (!nnk_find(*g_nnk, packed)) {                                  /* 0x4d36e0 */
        if (!quiet) c->missing(path);
        return 0;
    }
    void *o = pool_alloc(&g_gobj.pool[GP_SCRIPT], 0x210);             /* 0x43ab50 */
    /* (retail's EH frame frees the slot if the constructor throws: as the map load's, PORT-DEBT ctor-unwind) */
    o = o ? c->script_new(o) : 0;
    c->script_init(o, path, alias, a, b);
    c->script_run(o);
    return o;
}
