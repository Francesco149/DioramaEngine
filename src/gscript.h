/* gscript.h — starting a script (retail 0x43e070, .\game\g_scene.cpp: from the map load, the scripts, the dialogs …): the
 * player's aliases ("\x1…" in the data → "Adol…"); a running GoScript by either name isn't started again; its file
 * "data\map\<the map's directory><name>" (".xso" unless the path has an extension — or the raw path), looked up packed
 * ("%s.z", the VFS); then a GoScript built, set up and run to its first wait. */
#pragma once
#include <stdint.h>

typedef struct gscript_calls {            /* the unported callees, one per retail call site (rhost: retail call gates) */
    void *(*script_new)(void *o);         /* 0x43eaf1 → 0x490b30 (thiscall: GoScript's constructor) */
    void (*script_init)(void *o, const char *path, const char *name, int32_t a, int32_t b);   /* 0x43eb1e → 0x490bf0 (thiscall) */
    void (*script_run)(void *o);          /* 0x43eb25 → 0x491660 (gscript_vm.c script_run, ported; thiscall; rhost: its entry
                                           * context) */
    void (*missing)(const char *path);    /* 0x43ea52.. retail throws RuntimeError "StartScript target doesn't exist: %s" */
} gscript_calls;
extern gscript_calls g_gscript_calls;

#define GSCRIPT_ALIASES 31
extern const char *const gscript_alias[GSCRIPT_ALIASES][2];   /* .rdata 0x530448.. (from, to), in retail's order */
extern const uint32_t gscript_alias_va[GSCRIPT_ALIASES][2];   /* their retail addresses (rhost checks them at startup) */

void *script_start(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw);   /* FUN_0043e070 (cdecl) */
