/* gfile.h — retail's File class (`.\core\` file layer, 0x4c1840..0x4c1dca; vtable .rdata 0x52bdc0: [0] the vector deleting
 * destructor 0x401190, [1] Create 0x4c1870, [2] OpenRead 0x4c18f0, [3] OpenWrite 0x4c1960, [4] Close 0x4c19b0, [5] Seek
 * 0x4c1a00, [6] Read 0x4c1aa0, [7] Write 0x4c1ba0, [8] Flush 0x4c1c90; non-virtual GetPosition 0x4c19e0, GetSize 0x4c1cc0,
 * GetWriteTime 0x4c1d30, the destructor 0x4c1da0, the constructor 0x401170) and the helpers they reach: the I/O yield
 * 0x4c1840, the overlapped completion routine 0x4c1a80, the directory maker 0x4c7740, the existence probe 0x4c1cf0.
 * On an OS index ≥ 0xB (system.h g_os_index) every open adds FILE_FLAG_OVERLAPPED: reads / writes then go through
 * ReadFileEx / WriteFileEx at the object's own position (+0x0C) with an alertable SleepEx(INFINITE) for the completion
 * (the byte count rides back in hEvent), the read clamped to the size taken at the open (+0x10); otherwise plain ReadFile /
 * WriteFile at the handle's position, every 2 MiB of them a SleepEx(1, TRUE) (0x4c1840). Errors: 0x80FF0009 open,
 * 0x80FF000A read (also an overlapped write's), 0x80FF000B write, 0x80FF000C seek, E_FAIL flush.
 * Retail globals behind g_gfile (tools/rhost binds them); every Win32 call one gfile_calls field per retail call site
 * (rhost binds retail's IAT slots: rh_files.c's hermetic overrides). */
#pragma once
#include <stdint.h>
#include <windows.h>

#define GFILE_E_OPEN ((int32_t)0x80FF0009)
#define GFILE_E_READ ((int32_t)0x80FF000A)
#define GFILE_E_WRITE ((int32_t)0x80FF000B)
#define GFILE_E_SEEK ((int32_t)0x80FF000C)
#define GFILE_E_FAIL ((int32_t)0x80004005)   /* E_FAIL: Flush */
#define GFILE_OVL 0x40000000u                /* FILE_FLAG_OVERLAPPED in the flags */
#define GFILE_YIELD_BYTES 0x200000u          /* 0x4c1840: past 2 MiB read / written synchronously, a SleepEx(1, TRUE) */

typedef struct gfile {                    /* 0x14 bytes (gsave.h sv_file, ginifile.h gi_file, gwnddemo.h dw_file, gtables.h
                                           * gt_file, gmodel.h mdl_file: views of it) */
    const void *vt;                       /* +0x00 .rdata 0x52bdc0 */
    HANDLE h;                             /* +0x04 INVALID_HANDLE_VALUE closed */
    uint32_t flags;                       /* +0x08 the CreateFile flags and attributes (| GFILE_OVL on an OS index ≥ 0xB) */
    uint32_t pos;                         /* +0x0C overlapped: the position (Read / Write / Seek / GetPosition) */
    uint32_t size;                        /* +0x10 overlapped: GetFileSize at OpenRead (Read clamps to it; Create / OpenWrite
                                           * leave it) */
} gfile;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gfile) == 0x14 && __builtin_offsetof(gfile, h) == 4 && __builtin_offsetof(gfile, flags) == 8 &&
               __builtin_offsetof(gfile, pos) == 0xc && __builtin_offsetof(gfile, size) == 0x10, "gfile");
#endif

typedef struct gfile_refs {               /* retail addresses in the comments */
    const void *vt;                       /* .rdata 0x52bdc0 File's vtable (the destructor writes it) */
    const uint32_t *os_index;             /* 0x5dac1c (system.h g_os_index): ≥ 0xB overlapped */
    uint32_t *since_yield;                /* 0x5b9560 bytes moved synchronously since the last yield (0x4c1840) */
    LPOVERLAPPED_COMPLETION_ROUTINE done; /* .text 0x4c1a80 the completion routine handed to ReadFileEx / WriteFileEx (the
                                           * port's own: file_done) */
} gfile_refs;
extern gfile_refs g_gfile;

typedef struct gfile_calls {              /* one per retail call site: retail's IAT slot [VA], the site, its depth below the
                                           * function's entry ESP (tools/ida/spdelta.py) */
    /* 0x4c1840 the yield (no frame) */
    DWORD (WINAPI *yd_sleep)(DWORD ms, BOOL alert);      /* 0x4c1859 → [0x52b20c] SleepEx (1, TRUE); depth 8 */
    /* 0x4c1870 Create (thiscall, retn 8; ebx ebp esi edi) */
    HANDLE (WINAPI *cr_open)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);   /* 0x4c18a5 → [0x52b224]
                                           * CreateFileA (GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, flags, NULL; via ebp); 0x2c */
    HANDLE (WINAPI *cr_open2)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);  /* 0x4c18c9 → the same,
                                           * after 0x4c7740 (0x4c18b2, depth 0x18: ported, direct); 0x2c */
    /* 0x4c18f0 OpenRead (thiscall, retn 8; esi edi) */
    HANDLE (WINAPI *or_open)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);   /* 0x4c191d → [0x52b224]
                                           * (GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, flags, NULL); 0x24 */
    DWORD (WINAPI *or_size)(HANDLE, LPDWORD);            /* 0x4c1942 → [0x52b07c] GetFileSize (overlapped; NULL); 0x10 */
    /* 0x4c1960 OpenWrite (thiscall, retn 8; esi) */
    HANDLE (WINAPI *ow_open)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);   /* 0x4c1991 → [0x52b224]
                                           * (GENERIC_WRITE, 0, NULL, OPEN_EXISTING, the caller's flags unmodified, NULL); 0x20 */
    /* 0x4c19b0 Close (thiscall; esi) */
    BOOL (WINAPI *cl_close)(HANDLE);      /* 0x4c19be → [0x52b240] CloseHandle; 8 */
    /* 0x4c19e0 GetPosition (thiscall; no frame) */
    DWORD (WINAPI *gp_seek)(HANDLE, LONG, PLONG, DWORD); /* 0x4c19f7 → [0x52b080] SetFilePointer (0, NULL, FILE_CURRENT); 0x10 */
    /* 0x4c1a00 Seek (thiscall, retn 8; esi) */
    DWORD (WINAPI *sk_size)(HANDLE, LPDWORD);            /* 0x4c1a3e → [0x52b07c] GetFileSize (overlapped, FILE_END); 0xc */
    DWORD (WINAPI *sk_seek)(HANDLE, LONG, PLONG, DWORD); /* 0x4c1a66 → [0x52b080] SetFilePointer (d, NULL, method); 0x14 */
    /* 0x4c1aa0 Read (thiscall, retn 0Ch; sub esp, 14h, esi) */
    BOOL (WINAPI *rd_readex)(HANDLE, LPVOID, DWORD, LPOVERLAPPED, LPOVERLAPPED_COMPLETION_ROUTINE);   /* 0x4c1b17 →
                                           * [0x52b088] ReadFileEx (the routine g_gfile.done); 0x2c */
    DWORD (WINAPI *rd_wait)(DWORD ms, BOOL alert);       /* 0x4c1b25 → [0x52b20c] SleepEx (INFINITE, TRUE); 0x20 */
    BOOL (WINAPI *rd_read)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);   /* 0x4c1b72 → [0x52b084] ReadFile (…, NULL);
                                           * 0x2c (then 0x4c1840 at 0x4c1b8b, depth 0x1c: ported, direct) */
    /* 0x4c1ba0 Write (thiscall, retn 0Ch; sub esp, 14h, esi) */
    BOOL (WINAPI *wr_writeex)(HANDLE, LPCVOID, DWORD, LPOVERLAPPED, LPOVERLAPPED_COMPLETION_ROUTINE);   /* 0x4c1bff →
                                           * [0x52b090] WriteFileEx; 0x2c */
    DWORD (WINAPI *wr_wait)(DWORD ms, BOOL alert);       /* 0x4c1c0d → [0x52b20c] SleepEx (INFINITE, TRUE); 0x20 */
    BOOL (WINAPI *wr_write)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);   /* 0x4c1c52 → [0x52b08c] WriteFile (…, NULL);
                                           * 0x2c (then 0x4c1840 at 0x4c1c77, depth 0x1c) */
    /* 0x4c1c90 Flush (thiscall; no frame) */
    BOOL (WINAPI *fl_flush)(HANDLE);      /* 0x4c1ca1 → [0x52b094] FlushFileBuffers; 4 */
    /* 0x4c1cc0 GetSize (thiscall; no frame) */
    DWORD (WINAPI *gs_size)(HANDLE, LPDWORD);            /* 0x4c1cde → [0x52b07c] GetFileSize (NULL); 8 */
    /* 0x4c1cf0 the existence probe (cdecl; no frame) */
    HANDLE (WINAPI *ex_open)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);   /* 0x4c1d07 → [0x52b224]
                                           * (0, share, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL); 0x1c */
    BOOL (WINAPI *ex_close)(HANDLE);      /* 0x4c1d15 → [0x52b240] CloseHandle; 4 */
    /* 0x4c1d30 GetWriteTime (thiscall, retn 4; sub esp, 10h, esi) */
    BOOL (WINAPI *wt_time)(HANDLE, LPFILETIME, LPFILETIME, LPFILETIME);   /* 0x4c1d5a → [0x52b0a0] GetFileTime (NULL, NULL,
                                           * &last write); 0x24 */
    BOOL (WINAPI *wt_local)(const FILETIME *, LPFILETIME);   /* 0x4c1d78 → [0x52b09c] FileTimeToLocalFileTime (unchecked);
                                           * 0x1c */
    BOOL (WINAPI *wt_sys)(const FILETIME *, LPSYSTEMTIME);   /* 0x4c1d84 → [0x52b098] FileTimeToSystemTime; 0x1c */
    /* 0x4c1da0 the destructor (thiscall; esi) */
    BOOL (WINAPI *dt_close)(HANDLE);      /* 0x4c1db4 → [0x52b240] CloseHandle; 8 */
    /* 0x401190 the vector deleting destructor (thiscall, retn 4; esi): 0x4c1da0 at 0x401193 (depth 4: ported, direct) */
    void (*vd_delete)(void *p);           /* 0x4011a0 → 0x4f5f4d operator delete (cdecl; flags bit 0); 8 */
    /* 0x4c7740 the directory maker (cdecl; sub esp, 10Ch, the cookie; ebx ebp esi edi after the first calls) — its
     * 0x4c3640 (0x4c7770, 0x110), _mbsrchr 0x4f71f6 (0x4c777c, 0x118), _mbschr 0x4f7123 (0x4c77b3, 0x124): ported, direct
     * (gscr_scene.c path_slashes, mbcs.c mbcs_rchr / mbcs_chr) */
    DWORD (WINAPI *md_attr)(LPCSTR);      /* 0x4c77cc → [0x52b0ac] GetFileAttributesA (via edi); 0x120 */
    BOOL (WINAPI *md_mkdir)(LPCSTR, LPSECURITY_ATTRIBUTES);   /* 0x4c77d9 → [0x52b0b0] CreateDirectoryA (NULL; via ebp);
                                           * 0x124 */
} gfile_calls;
extern gfile_calls g_gfile_calls;

gfile *file_ctor(gfile *f);               /* FUN_00401170 (thiscall; EAX f): vt, −1, 0, 0, 0 */
gfile *file_vdtor(gfile *f, uint32_t flags);   /* FUN_00401190 (thiscall, retn 4; vtable [0]; EAX f) */
uint32_t io_yield(uint32_t n);            /* FUN_004c1840 (cdecl; EAX the count, or SleepEx's 0 past the threshold) */
int32_t file_create(gfile *f, const char *path, uint32_t attr);       /* FUN_004c1870 (thiscall, retn 8) */
int32_t file_open_read(gfile *f, const char *path, uint32_t attr);    /* FUN_004c18f0 (thiscall, retn 8) */
int32_t file_open_write(gfile *f, const char *path, uint32_t attr);   /* FUN_004c1960 (thiscall, retn 8) */
uint32_t file_close(gfile *f);            /* FUN_004c19b0 (thiscall; EAX 0, or the handle −1 when closed already) */
uint32_t file_tell(const gfile *f);       /* FUN_004c19e0 (thiscall) */
int32_t file_seek(gfile *f, int32_t d, uint32_t method);   /* FUN_004c1a00 (thiscall, retn 8) */
VOID CALLBACK file_done(DWORD err, DWORD n, LPOVERLAPPED ov);   /* FUN_004c1a80 (stdcall: the completion routine) */
int32_t file_read(gfile *f, void *buf, uint32_t n, uint32_t *got);           /* FUN_004c1aa0 (thiscall, retn 0Ch) */
int32_t file_write(gfile *f, const void *buf, uint32_t n, uint32_t *done);   /* FUN_004c1ba0 (thiscall, retn 0Ch) */
int32_t file_flush(gfile *f);             /* FUN_004c1c90 (thiscall) */
uint32_t file_size(const gfile *f);       /* FUN_004c1cc0 (thiscall; −1 closed) */
uint8_t gfile_exists(const char *path, uint32_t share);   /* FUN_004c1cf0 (cdecl; AL) — unpack.c file_exists today */
uint8_t file_mtime(gfile *f, SYSTEMTIME *st);   /* FUN_004c1d30 (thiscall, retn 4; AL) */
uint32_t file_dtor(gfile *f);             /* FUN_004c1da0 (thiscall; EAX as file_close) */
uint32_t path_mkdirs(const char *path, uint8_t strip_name);   /* FUN_004c7740 (cdecl; EAX the last call's: GetFileAttributesA
                                           * + 1, or CreateDirectoryA's) */

/* the callers' own views of the object (gsave.h sv_file, ginifile.h gi_file, …): adapters with their pointer types, for
 * their call structs' port defaults — GFILE_VIEW(sv_file, svf) defines svf_create / svf_open / svf_write / svf_read /
 * svf_size / svf_tell / svf_close / svf_dtor (static inline: only the used ones are emitted) */
#define GFILE_VIEW(T, p) \
    static inline int32_t p##_create(T *f, const char *path, uint32_t a) { return file_create((gfile *)(void *)f, path, a); } \
    static inline int32_t p##_open(T *f, const char *path, uint32_t a) { return file_open_read((gfile *)(void *)f, path, a); } \
    static inline int32_t p##_write(T *f, const void *b, uint32_t n, uint32_t *d) { return file_write((gfile *)(void *)f, b, n, d); } \
    static inline int32_t p##_read(T *f, void *b, uint32_t n, uint32_t *g) { return file_read((gfile *)(void *)f, b, n, g); } \
    static inline uint32_t p##_size(T *f) { return file_size((const gfile *)(const void *)f); } \
    static inline uint32_t p##_tell(T *f) { return file_tell((const gfile *)(const void *)f); } \
    static inline void p##_close(T *f) { file_close((gfile *)(void *)f); } \
    static inline void p##_dtor(T *f) { file_dtor((gfile *)(void *)f); }
