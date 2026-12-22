/* ysf/d3dcore.c — see ysf/d3dcore.h */
#include "ysf/d3dcore.h"
#include <stdio.h>
#include <string.h>

dcore_refs g_dcore;
dcore_calls g_dcore_calls;

/* ---------------------------------------------------------------- the profile folders of old Windows */

/* YSF_00528070 (Ys VI: 0x4f1100, unported): NT 4 / 5, NT 6+ with the legacy flag — "fsetup.dll" beside the exe or in the
 * nearest directory above, its GetUserPath(user, out) (non-zero: + "\Application Data\FALCOM\", 0; quirk: the library stays
 * loaded); else the desktop's folder, cut at its last '\' twice, + "\<user>\Application Data\FALCOM\", 1; failed: −1 */
int32_t dc_folder_shell(char *out, const char *user, char *unused)
{
    (void)unused;
    const dcore_calls *c = &g_dcore_calls;
    char path[260];
    if (c->module_name(NULL, path, 0x104)) {
        HMODULE m = NULL;                                   /* retail: unset if the path has no '\' (it always has) */
        do {
            unsigned char *p = c->rchr((unsigned char *)path, '\\');
            if (!p) break;
            memcpy(p, "\\fsetup.dll", 12);
            m = c->load(path);
            p = c->rchr((unsigned char *)path, '\\');
            if (!p) break;
            *p = 0;
        } while (!m);
        if (m) {
            int32_t (*fn)(const char *, char *) = (int32_t (*)(const char *, char *))(void *)c->proc(m, "GetUserPath");
            if (fn && fn(user, out)) {
                strcat(out, "\\Application Data\\FALCOM\\");
                return 0;
            }
            c->unload(m);
        }
    }
    void *mal, *pidl;                                       /* IMalloc: +0x14 Free, +0x08 Release */
    if (c->sh_malloc(&mal) < 0) return -1;
    c->sh_folder(c->desktop(), 0, &pidl);
    c->sh_path(pidl, out);
    (*(void (WINAPI ***)(void *, void *))mal)[5](mal, pidl);
    (*(ULONG (WINAPI ***)(void *))mal)[2](mal);
    unsigned char *p = c->rchr((unsigned char *)out, '\\');
    if (!p) return -1;
    *p = 0;
    p = c->rchr((unsigned char *)out, '\\');
    if (!p) return -1;
    sprintf((char *)p, "\\%s%s", user, "\\Application Data\\FALCOM\\");
    return 1;
}

/* YSF_005282a0 (Ys VI: 0x4f0f40, unported): Windows 9x — the exe's path cut back to its last component starting with "falcom"
 * (any case; what follows it in that component stays) + "\USERS\" [+ user + "\"]: 0; none: −1 */
int32_t dc_folder_win9x(char *out, const char *user, char *unused)
{
    (void)unused;
    const dcore_calls *c = &g_dcore_calls;
    c->module_name(NULL, out, 0x104);
    unsigned char *p;
    while ((p = c->rchr((unsigned char *)out, '\\')) && c->strnicmp_("\\falcom", (const char *)p, 7)) *p = 0;
    if (!p) return -1;
    strcat(out, "\\USERS\\");
    if (*user) {
        strcat(out, user);
        strcat(out, "\\");
    }
    return 0;
}

/* ---------------------------------------------------------------- sound */

/* YSF_00529950: the sound thread, at the configured priority; no thread: E_FAIL */
HRESULT dc_thread_start(void)
{
    const HANDLE t = (HANDLE)g_dcore_calls.thread_new(NULL, 0, g_dcore_calls.thread_fn, NULL, 0, g_dcore.tid);
    *g_dcore.thread = t;
    if (!t) return (HRESULT)0x80004005;
    if (*g_dcore.priority) g_dcore_calls.thread_prio(t, *g_dcore.priority);
    return 0;
}

/* YSF_00514390 (thiscall): the stream groups' destructor */
void dc_groups_free(void *g) { g_dcore_calls.groups_free(g); }
