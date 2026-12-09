/* Windows file search that calls kernel32, not dirent.
   libmingwex readdir() calls _findfirst32. The port used to define that
   symbol (MinGW's _findfirst macro renames it) and implement it with
   readdir, so the two calls recursed until the stack overflowed. */
#ifndef MA_WFIND_H
#define MA_WFIND_H

#ifdef __cplusplus
extern "C" {
#endif

/* Plain layout, no packing surprises. Times are seconds since 1970. */
struct MaWFind {
    unsigned attrib;
    long time_create;
    long time_access;
    long time_write;
    unsigned long size;
    char name[260];
};

intptr_t ma_wfind_first(const char* spec, struct MaWFind* out);
int ma_wfind_next(intptr_t handle, struct MaWFind* out);
int ma_wfind_close(intptr_t handle);

/* Copies the native WIN32_FIND_DATAA into out (outBytes bytes, from the start).
   The handle is a kernel32 search handle. Returns (void*)(intptr_t)-1 on failure. */
void* ma_k32_find_first(const char* spec, void* out, unsigned outBytes);
int ma_k32_find_next(void* handle, void* out, unsigned outBytes);
int ma_k32_find_close(void* handle);

#ifdef __cplusplus
}
#endif

#endif
