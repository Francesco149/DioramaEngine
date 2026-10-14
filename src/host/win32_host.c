/* win32_host.c — see win32_host.h. Host unit-test build only. */
#include "win32_host.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* handles are tagged: 1 = file (stdio), 2 = mapping (heap copy of the whole file —
 * tests only map small fixtures; MapViewOfFile returns it, UnmapViewOfFile frees it) */
typedef struct { int kind; FILE *f; uint8_t *data; size_t size; } hobj;

HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, void *sa, DWORD disp, DWORD flags, HANDLE tmpl)
{
    (void)access; (void)share; (void)sa; (void)disp; (void)flags; (void)tmpl;
    FILE *f = fopen(name, "rb");
    if (!f) return INVALID_HANDLE_VALUE;
    hobj *h = calloc(1, sizeof *h);
    h->kind = 1; h->f = f;
    return h;
}
DWORD GetFileSize(HANDLE h, DWORD *hi)
{
    FILE *f = ((hobj *)h)->f;
    long cur = ftell(f);
    fseek(f, 0, SEEK_END);
    long long n = ftell(f);
    fseek(f, cur, SEEK_SET);
    if (hi) *hi = (DWORD)(n >> 32);
    return (DWORD)n;
}
BOOL ReadFile(HANDLE h, void *buf, DWORD n, DWORD *got, void *ov)
{
    (void)ov;
    FILE *f = ((hobj *)h)->f;
    size_t r = fread(buf, 1, n, f);
    if (got) *got = (DWORD)r;
    return !ferror(f);
}
DWORD SetFilePointer(HANDLE h, LONG dist, LONG *hi, DWORD method)
{
    (void)hi; (void)method;
    if (fseek(((hobj *)h)->f, (long)(DWORD)dist, SEEK_SET)) return INVALID_SET_FILE_POINTER;
    return (DWORD)dist;
}
BOOL CloseHandle(HANDLE h)
{
    if (!h || h == INVALID_HANDLE_VALUE) return FALSE;
    hobj *x = h;
    if (x->kind == 1) fclose(x->f);
    free(x);
    return TRUE;
}
HANDLE CreateFileMappingA(HANDLE h, void *sa, DWORD prot, DWORD hi, DWORD lo, LPCSTR name)
{
    (void)sa; (void)prot; (void)hi; (void)lo; (void)name;
    FILE *f = ((hobj *)h)->f;
    hobj *m = calloc(1, sizeof *m);
    m->kind = 2;
    m->size = GetFileSize(h, NULL);
    m->data = malloc(m->size ? m->size : 1);
    long cur = ftell(f);
    fseek(f, 0, SEEK_SET);
    size_t got = fread(m->data, 1, m->size, f);
    fseek(f, cur, SEEK_SET);
    if (got != m->size) { free(m->data); free(m); return NULL; }
    return m;
}
LPVOID MapViewOfFile(HANDLE m, DWORD access, DWORD hi, DWORD lo, size_t n)
{
    (void)access; (void)hi; (void)lo; (void)n;
    return ((hobj *)m)->data;
}
BOOL UnmapViewOfFile(LPCVOID p) { free((void *)p); return TRUE; }
