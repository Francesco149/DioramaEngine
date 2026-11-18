/* rh_dll.c — game DLLs loaded inside rhost's deterministic platform.
 *
 * wuvorbis.dll (release\programs, the Ogg Vorbis decoder retail loads by name and drives through 20 wu_ov_* exports)
 * carries its own static CRT: its DllMain copies the command line and environment into a private heap
 * (HeapCreate + an SBH on VirtualAlloc), and the decoder's buffers come from there. Those addresses end up in retail's
 * OggVorbis_File structs (arena objects, e.g. 0x20082790..0x20082a00) and depended on the HOST: under wine the host's
 * argv length moved them (a 900-frame boot hashed three ways for three command lines, 2026-11-18); a headless process
 * (no d3d9.dll) lays its address space out differently from a real-device one.
 *
 * So the DLL is mapped here instead of by the OS loader: sections at its preferred base (relocated if that is taken),
 * every import bound to what RETAIL's IAT holds for the same name — rhost's arena heap, the fixed command line /
 * environment, the file overlay, the scrub thunks — or the real export when retail does not import it; then its
 * DllMain(PROCESS_ATTACH) runs. GetProcAddress on it reads its export table (rh_files.c). Nothing of it is the OS's. */
#include "rhost.h"

#define MAXDLL 4
static struct { char name[64]; uint8_t *base; uint32_t size; } g_dll[MAXDLL]; static int g_ndll;

static int is_det_dll(const char *b) { return !_stricmp(b, "wuvorbis.dll"); }
HMODULE rh_dll_find(HMODULE m) { for (int i = 0; i < g_ndll; i++) if ((HMODULE)g_dll[i].base == m) return m; return NULL; }

FARPROC rh_dll_export(HMODULE m, const char *name)
{
    uint8_t *base = (uint8_t *)m;
    IMAGE_NT_HEADERS32 *nt = (void *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY *dd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dd->VirtualAddress) return NULL;
    IMAGE_EXPORT_DIRECTORY *e = (void *)(base + dd->VirtualAddress);
    const uint32_t *names = (void *)(base + e->AddressOfNames), *funcs = (void *)(base + e->AddressOfFunctions);
    const uint16_t *ords = (void *)(base + e->AddressOfNameOrdinals);
    uint32_t ord;
    if (!HIWORD((uintptr_t)name)) ord = (uint32_t)(uintptr_t)name - e->Base;
    else {
        ord = 0xffffffffu;
        for (uint32_t i = 0; i < e->NumberOfNames; i++) if (!strcmp((const char *)(base + names[i]), name)) { ord = ords[i]; break; }
    }
    if (ord >= e->NumberOfFunctions) return NULL;
    uint32_t rva = funcs[ord];
    if (rva >= dd->VirtualAddress && rva < dd->VirtualAddress + dd->Size) return NULL;   /* forwarder: none in wuvorbis */
    return (FARPROC)(base + rva);
}

/* the path the OS loader would take (its search order), without running anything of the DLL */
static int locate(const char *name, char *path, size_t n)
{
    HMODULE h = LoadLibraryExA(name, NULL, DONT_RESOLVE_DLL_REFERENCES);
    if (!h) return -1;
    DWORD k = GetModuleFileNameA(h, path, (DWORD)n);
    FreeLibrary(h);
    return k ? 0 : -1;
}

HMODULE rh_dll_load(const char *name)
{
    const char *b = strrchr(name, '\\'); b = b ? b + 1 : name;
    if (!is_det_dll(b)) return NULL;
    for (int i = 0; i < g_ndll; i++) if (!_stricmp(g_dll[i].name, b)) return (HMODULE)g_dll[i].base;
    if (g_ndll == MAXDLL) rh_fatal("rh_dll: too many");
    char path[MAX_PATH];
    if (locate(name, path, sizeof path)) { rh_log("rh_dll: %s not found\n", name); return NULL; }
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *file = malloc((size_t)n);
    if (fread(file, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(file); return NULL; }
    fclose(f);
    IMAGE_NT_HEADERS32 *nt = (void *)(file + ((IMAGE_DOS_HEADER *)file)->e_lfanew);
    uint32_t ib = nt->OptionalHeader.ImageBase, sz = nt->OptionalHeader.SizeOfImage;
    uint8_t *base = VirtualAlloc((void *)(uintptr_t)ib, sz, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!base) base = VirtualAlloc(NULL, sz, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!base) rh_fatal("rh_dll: cannot map %s", path);
    memcpy(base, file, nt->OptionalHeader.SizeOfHeaders);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        uint32_t raw = sec[i].SizeOfRawData;
        if (raw > sec[i].Misc.VirtualSize && sec[i].Misc.VirtualSize) raw = sec[i].Misc.VirtualSize;
        if (raw) memcpy(base + sec[i].VirtualAddress, file + sec[i].PointerToRawData, raw);
    }
    nt = (void *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    int32_t delta = (int32_t)((uint32_t)(uintptr_t)base - ib);
    if (delta) {
        IMAGE_DATA_DIRECTORY *rd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
        if (!rd->VirtualAddress) rh_fatal("rh_dll: %s not at its base %08x and no relocations", b, ib);
        for (IMAGE_BASE_RELOCATION *r = (void *)(base + rd->VirtualAddress);
             (uint8_t *)r < base + rd->VirtualAddress + rd->Size && r->SizeOfBlock; r = (void *)((uint8_t *)r + r->SizeOfBlock))
            for (uint32_t k = 0; k < (r->SizeOfBlock - sizeof *r) / 2; k++) {
                uint16_t e = ((uint16_t *)(r + 1))[k];
                if (e >> 12 == IMAGE_REL_BASED_HIGHLOW) *(int32_t *)(base + r->VirtualAddress + (e & 0xfff)) += delta;
            }
    }
    int own = 0, real = 0;
    IMAGE_DATA_DIRECTORY *idd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    for (IMAGE_IMPORT_DESCRIPTOR *d = (void *)(base + idd->VirtualAddress); idd->VirtualAddress && d->Name; d++) {
        HMODULE h = LoadLibraryA((const char *)(base + d->Name));
        IMAGE_THUNK_DATA32 *ilt = (void *)(base + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        IMAGE_THUNK_DATA32 *iat = (void *)(base + d->FirstThunk);
        for (; ilt->u1.AddressOfData; ilt++, iat++) {
            void *p = NULL;
            if (!(ilt->u1.Ordinal & IMAGE_ORDINAL_FLAG32)) {
                const char *fn = (const char *)((IMAGE_IMPORT_BY_NAME *)(base + ilt->u1.AddressOfData))->Name;
                if ((p = iat_lookup(fn))) own++;                     /* retail's binding (rhost's overrides, thunked) */
                else if ((p = (void *)GetProcAddress(h, fn))) real++;
                else rh_fatal("rh_dll: %s imports %s, not found", b, fn);
            } else if (!(p = (void *)GetProcAddress(h, (LPCSTR)(uintptr_t)(ilt->u1.Ordinal & 0xffff)))) rh_fatal("rh_dll: %s ordinal import", b);
            else real++;
            iat->u1.Function = (uint32_t)(uintptr_t)p;
        }
    }
    if (nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].VirtualAddress) rh_fatal("rh_dll: %s has TLS callbacks", b);
    snprintf(g_dll[g_ndll].name, sizeof g_dll[0].name, "%s", b);
    g_dll[g_ndll].base = base; g_dll[g_ndll].size = sz; g_ndll++;
    free(file);
    BOOL (WINAPI *entry)(HINSTANCE, DWORD, LPVOID) = (void *)(base + nt->OptionalHeader.AddressOfEntryPoint);
    BOOL ok = nt->OptionalHeader.AddressOfEntryPoint ? entry((HINSTANCE)base, DLL_PROCESS_ATTACH, NULL) : TRUE;
    rh_log("rh_dll: %s mapped at %p (base %08x), %d imports bound as retail's, %d real; DllMain -> %d\n", path, (void *)base, ib, own, real, ok);
    if (!ok) rh_fatal("rh_dll: %s DllMain failed", b);
    return (HMODULE)base;
}

/* rh_snap.c: the writable sections of the DLLs mapped here (their globals: the CRT's heap bookkeeping, the decoder's) */
int rh_dll_ranges(uint32_t (*r)[2], int max)
{
    int n = 0;
    for (int i = 0; i < g_ndll; i++) {
        IMAGE_NT_HEADERS32 *nt = (void *)(g_dll[i].base + ((IMAGE_DOS_HEADER *)g_dll[i].base)->e_lfanew);
        IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
        for (int k = 0; k < nt->FileHeader.NumberOfSections && n < max; k++) {
            if (!(sec[k].Characteristics & IMAGE_SCN_MEM_WRITE) || (sec[k].Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
            uint32_t lo = (uint32_t)(uintptr_t)g_dll[i].base + sec[k].VirtualAddress;
            r[n][0] = lo & ~0xfffu; r[n][1] = (lo + sec[k].Misc.VirtualSize + 0xfffu) & ~0xfffu; n++;
        }
    }
    return n;
}
