/* Exercises kernel32 file search. Built only for the Windows cross compile.
   CI runs it under Wine and also checks that wmig.exe's _findfirst32 does
   not call readdir. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "ma_wfind.h"

static int fail(const char* msg)
{
    fprintf(stderr, "ma_find_smoke: %s\n", msg);
    return 1;
}

int main(void)
{
    char root[MAX_PATH];
    DWORD n = GetTempPathA(sizeof root, root);
    if (n == 0 || n >= sizeof root) return fail("GetTempPath");
    char dir[MAX_PATH];
    snprintf(dir, sizeof dir, "%sma-find-%lu", root, GetTickCount());
    if (!CreateDirectoryA(dir, NULL)) return fail("CreateDirectory");
    char file[MAX_PATH];
    snprintf(file, sizeof file, "%s\\probe.txt", dir);
    HANDLE hf = CreateFileA(file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return fail("CreateFile");
    DWORD wrote = 0;
    WriteFile(hf, "ok", 2, &wrote, NULL);
    CloseHandle(hf);

    char spec[MAX_PATH];
    snprintf(spec, sizeof spec, "%s\\*.txt", dir);
    MaWFind got;
    intptr_t h = ma_wfind_first(spec, &got);
    if (h == -1) return fail("ma_wfind_first");
    int nameOk = strcmp(got.name, "probe.txt") == 0;
    int sizeOk = got.size == 2;
    ma_wfind_close(h);

    WIN32_FIND_DATAA fd;
    HANDLE k = FindFirstFileA(spec, &fd);
    int kOk = k != INVALID_HANDLE_VALUE && strcmp(fd.cFileName, "probe.txt") == 0;
    if (k != INVALID_HANDLE_VALUE) FindClose(k);

    DeleteFileA(file);
    RemoveDirectoryA(dir);
    if (!nameOk || !sizeOk) return fail("wrapper missed probe.txt");
    if (!kOk) return fail("kernel32 missed probe.txt");
    printf("ma_find_smoke: ok %s\n", got.name);
    return 0;
}
