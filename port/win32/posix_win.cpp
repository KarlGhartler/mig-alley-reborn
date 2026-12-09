/* POSIX calls the Linux compat layer makes, implemented with Winsock and Win32.
   This file is compiled WITHOUT -fpack-struct and WITHOUT port/win32/include,
   so the system headers here are MinGW's. Exported names match the shims. */
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <stdint.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void wsa_once(void)
{
    static int done = 0;
    if (!done) {
        WSADATA w;
        WSAStartup(MAKEWORD(2, 2), &w);
        done = 1;
    }
}

static SOCKET sock_of(int fd)
{
    intptr_t h = _get_osfhandle(fd);
    return (SOCKET)h;
}

static int fail_sock(void)
{
    errno = EIO;
    return -1;
}

extern "C" int ma_posix_socket(int domain, int type, int protocol)
{
    wsa_once();
    SOCKET s = socket(domain, type, protocol);
    if (s == INVALID_SOCKET) return fail_sock();
    int fd = _open_osfhandle((intptr_t)s, _O_RDWR | _O_BINARY);
    if (fd < 0) { closesocket(s); return -1; }
    return fd;
}

extern "C" int ma_posix_bind(int fd, const void* addr, unsigned int len)
{
    return bind(sock_of(fd), (const struct sockaddr*)addr, (int)len) == 0 ? 0 : fail_sock();
}
extern "C" int ma_posix_connect(int fd, const void* addr, unsigned int len)
{
    return connect(sock_of(fd), (const struct sockaddr*)addr, (int)len) == 0 ? 0 : fail_sock();
}
extern "C" int ma_posix_listen(int fd, int backlog)
{
    return listen(sock_of(fd), backlog) == 0 ? 0 : fail_sock();
}
extern "C" int ma_posix_accept(int fd, void* addr, unsigned int* len)
{
    int wlen = len ? (int)*len : 0;
    SOCKET s = accept(sock_of(fd), (struct sockaddr*)addr, len ? &wlen : 0);
    if (s == INVALID_SOCKET) return fail_sock();
    if (len) *len = (unsigned int)wlen;
    int nfd = _open_osfhandle((intptr_t)s, _O_RDWR | _O_BINARY);
    if (nfd < 0) { closesocket(s); return -1; }
    return nfd;
}
extern "C" int ma_posix_shutdown(int fd, int how)
{
    return shutdown(sock_of(fd), how) == 0 ? 0 : fail_sock();
}

static int map_level(int level) { return level == 1 ? 0xffff : level; }
static int map_opt(int opt)
{
    switch (opt) {
    case 2: return SO_REUSEADDR;
    case 6: return SO_BROADCAST;
    case 7: return SO_SNDBUF;
    case 8: return SO_RCVBUF;
    case 20: return SO_RCVTIMEO;
    case 21: return SO_SNDTIMEO;
    default: return opt;
    }
}

extern "C" int ma_posix_setsockopt(int fd, int level, int opt, const void* val, unsigned int len)
{
    int wl = map_level(level);
    int wo = map_opt(opt);
    if ((opt == 20 || opt == 21) && len == sizeof(struct timeval)) {
        const struct timeval* tv = (const struct timeval*)val;
        DWORD ms = (DWORD)(tv->tv_sec * 1000 + tv->tv_usec / 1000);
        return setsockopt(sock_of(fd), wl, wo, (const char*)&ms, sizeof ms) == 0 ? 0 : fail_sock();
    }
    return setsockopt(sock_of(fd), wl, wo, (const char*)val, (int)len) == 0 ? 0 : fail_sock();
}
extern "C" int ma_posix_getsockopt(int fd, int level, int opt, void* val, unsigned int* len)
{
    int wlen = len ? (int)*len : 0;
    int rc = getsockopt(sock_of(fd), map_level(level), map_opt(opt), (char*)val, &wlen);
    if (len) *len = (unsigned int)wlen;
    return rc == 0 ? 0 : fail_sock();
}

extern "C" long ma_posix_send(int fd, const void* buf, unsigned long len, int flags)
{
    int n = send(sock_of(fd), (const char*)buf, (int)len, flags);
    return n < 0 ? fail_sock() : n;
}
extern "C" long ma_posix_recv(int fd, void* buf, unsigned long len, int flags)
{
    int n = recv(sock_of(fd), (char*)buf, (int)len, flags);
    return n < 0 ? fail_sock() : n;
}
extern "C" long ma_posix_sendto(int fd, const void* buf, unsigned long len, int flags, const void* to, unsigned int tolen)
{
    int n = sendto(sock_of(fd), (const char*)buf, (int)len, flags, (const struct sockaddr*)to, (int)tolen);
    return n < 0 ? fail_sock() : n;
}
extern "C" int ma_posix_getsockname(int fd, void* addr, unsigned int* len)
{
    int wlen = len ? (int)*len : 0;
    int rc = getsockname(sock_of(fd), (struct sockaddr*)addr, len ? &wlen : 0);
    if (len) *len = (unsigned int)wlen;
    return rc == 0 ? 0 : fail_sock();
}
extern "C" long ma_posix_recvfrom(int fd, void* buf, unsigned long len, int flags, void* from, unsigned int* fromlen)
{
    int wlen = fromlen ? (int)*fromlen : 0;
    int n = recvfrom(sock_of(fd), (char*)buf, (int)len, flags, (struct sockaddr*)from, fromlen ? &wlen : 0);
    if (fromlen) *fromlen = (unsigned int)wlen;
    return n < 0 ? fail_sock() : n;
}

/* Provide these ourselves. ws2_32's copies are stdcall and the shim declares cdecl. */
extern "C" uint16_t ma_posix_htons(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }
extern "C" uint16_t ma_posix_ntohs(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }
extern "C" uint32_t ma_posix_htonl(uint32_t v)
{
    return (v << 24) | ((v << 8) & 0x00ff0000u) | ((v >> 8) & 0x0000ff00u) | (v >> 24);
}
extern "C" uint32_t ma_posix_ntohl(uint32_t v) { return htonl(v); }
extern "C" uint32_t ma_posix_inet_addr(const char* cp) { wsa_once(); return inet_addr(cp); }
extern "C" char* ma_posix_inet_ntoa(struct in_addr in) { return inet_ntoa(in); }
extern "C" int ma_posix_inet_pton(int af, const char* src, void* dst) { wsa_once(); return inet_pton(af, src, dst); }
extern "C" const char* ma_posix_inet_ntop(int af, const void* src, char* dst, unsigned int size)
{
    wsa_once();
    return inet_ntop(af, src, dst, size);
}

/* POSIX addrinfo field order, not Winsock's. */
struct MaAddr {
    int ai_flags, ai_family, ai_socktype, ai_protocol;
    unsigned int ai_addrlen;
    void* ai_addr;
    char* ai_canonname;
    MaAddr* ai_next;
};

extern "C" int ma_posix_getaddrinfo(const char* node, const char* service, const void* hints_v, void** res)
{
    wsa_once();
    const MaAddr* hints = (const MaAddr*)hints_v;
    ADDRINFOA wh;
    memset(&wh, 0, sizeof wh);
    if (hints) {
        wh.ai_flags = hints->ai_flags;
        wh.ai_family = hints->ai_family;
        wh.ai_socktype = hints->ai_socktype;
        wh.ai_protocol = hints->ai_protocol;
    }
    ADDRINFOA* out = 0;
    if (getaddrinfo(node, service, hints ? &wh : 0, &out) != 0 || !out) {
        if (res) *res = 0;
        return -1;
    }
    MaAddr* head = 0;
    MaAddr** tail = &head;
    for (ADDRINFOA* a = out; a; a = a->ai_next) {
        MaAddr* m = (MaAddr*)calloc(1, sizeof *m);
        m->ai_flags = a->ai_flags;
        m->ai_family = a->ai_family;
        m->ai_socktype = a->ai_socktype;
        m->ai_protocol = a->ai_protocol;
        m->ai_addrlen = (unsigned int)a->ai_addrlen;
        if (a->ai_addr && a->ai_addrlen) {
            m->ai_addr = malloc(a->ai_addrlen);
            memcpy(m->ai_addr, a->ai_addr, a->ai_addrlen);
        }
        if (a->ai_canonname) m->ai_canonname = _strdup(a->ai_canonname);
        *tail = m;
        tail = &m->ai_next;
    }
    freeaddrinfo(out);
    if (res) *res = head;
    return 0;
}
extern "C" void ma_posix_freeaddrinfo(void* res)
{
    MaAddr* m = (MaAddr*)res;
    while (m) {
        MaAddr* n = m->ai_next;
        free(m->ai_addr);
        free(m->ai_canonname);
        free(m);
        m = n;
    }
}

extern "C" struct hostent* ma_posix_gethostbyname(const char* name)
{
    wsa_once();
    return gethostbyname(name);
}

struct MaFdSet { unsigned long bits[1024 / (8 * sizeof(unsigned long))]; };

static void to_ws(const MaFdSet* in, int nfds, fd_set* out)
{
    FD_ZERO(out);
    if (!in) return;
    for (int fd = 0; fd < nfds && fd < 1024; fd++) {
        unsigned long bit = 1ul << (fd % (8 * (int)sizeof(unsigned long)));
        unsigned off = (unsigned)fd / (8 * (unsigned)sizeof(unsigned long));
        if (in->bits[off] & bit) {
            SOCKET s = sock_of(fd);
            if (s != (SOCKET)INVALID_HANDLE_VALUE) FD_SET(s, out);
        }
    }
}
static void from_ws(MaFdSet* io, int nfds, const fd_set* ready)
{
    if (!io) return;
    MaFdSet old = *io;
    memset(io, 0, sizeof *io);
    if (!ready) return;
    for (int fd = 0; fd < nfds && fd < 1024; fd++) {
        unsigned long bit = 1ul << (fd % (8 * (int)sizeof(unsigned long)));
        unsigned off = (unsigned)fd / (8 * (unsigned)sizeof(unsigned long));
        if (!(old.bits[off] & bit)) continue;
        SOCKET s = sock_of(fd);
        if (s != (SOCKET)INVALID_HANDLE_VALUE && FD_ISSET(s, ready))
            io->bits[off] |= bit;
    }
}

extern "C" int ma_posix_select(int nfds, void* r, void* w, void* e, struct timeval* timeout)
{
    wsa_once();
    fd_set rr, ww, ee;
    to_ws((MaFdSet*)r, nfds, &rr);
    to_ws((MaFdSet*)w, nfds, &ww);
    to_ws((MaFdSet*)e, nfds, &ee);
    int rc = select(0, r ? &rr : 0, w ? &ww : 0, e ? &ee : 0, timeout);
    if (rc < 0) return fail_sock();
    from_ws((MaFdSet*)r, nfds, r ? &rr : 0);
    from_ws((MaFdSet*)w, nfds, w ? &ww : 0);
    from_ws((MaFdSet*)e, nfds, e ? &ee : 0);
    return rc;
}

extern "C" int ioctl(int fd, unsigned long request, ...)
{
    va_list ap;
    va_start(ap, request);
    unsigned long* arg = va_arg(ap, unsigned long*);
    va_end(ap);
    if (request == 0x5421) { /* Linux FIONBIO */
        u_long nb = arg ? (u_long)*arg : 0;
        return ioctlsocket(sock_of(fd), FIONBIO, &nb) == 0 ? 0 : fail_sock();
    }
    u_long v = arg ? (u_long)*arg : 0;
    return ioctlsocket(sock_of(fd), request, &v) == 0 ? 0 : fail_sock();
}

extern "C" int ma_fcntl(int fd, int cmd, ...)
{
    /* Same numbers as port/win32/include/sys/socket.h. MinGW's fcntl.h has neither. */
    const int MA_F_GETFL = 3, MA_F_SETFL = 4, MA_O_NONBLOCK = 04000;
    int arg = 0;
    if (cmd == MA_F_SETFL) {
        va_list ap;
        va_start(ap, cmd);
        arg = va_arg(ap, int);
        va_end(ap);
    }
    if (cmd == MA_F_GETFL) return 0;
    if (cmd == MA_F_SETFL) {
        u_long nb = (arg & MA_O_NONBLOCK) ? 1u : 0u;
        SOCKET s = sock_of(fd);
        if (s != (SOCKET)INVALID_HANDLE_VALUE)
            ioctlsocket(s, FIONBIO, &nb);
        return 0;
    }
    errno = EINVAL;
    return -1;
}

extern "C" void* mmap(void* addr, size_t length, int prot, int flags, int fd, long offset)
{
    (void)addr;
    HANDLE h = (HANDLE)_get_osfhandle(fd);
    if (h == INVALID_HANDLE_VALUE || length == 0) return (void*)-1;
    DWORD protect = PAGE_READONLY;
    DWORD access = FILE_MAP_READ;
    if (prot & 2) {
        if (flags & 2) { protect = PAGE_WRITECOPY; access = FILE_MAP_COPY; }
        else { protect = PAGE_READWRITE; access = FILE_MAP_WRITE; }
    }
    HANDLE mapping = CreateFileMappingA(h, NULL, protect, 0, 0, NULL);
    if (!mapping) return (void*)-1;
    void* view = MapViewOfFile(mapping, access,
        (DWORD)((unsigned long long)offset >> 32), (DWORD)offset, length);
    CloseHandle(mapping);
    return view ? view : (void*)-1;
}
extern "C" int munmap(void* addr, size_t length)
{
    (void)length;
    return addr && addr != (void*)-1 && UnmapViewOfFile(addr) ? 0 : -1;
}

extern "C" int setenv(const char* name, const char* value, int overwrite)
{
    if (!name || !value) { errno = EINVAL; return -1; }
    if (!overwrite && getenv(name)) return 0;
    size_t n = strlen(name) + strlen(value) + 2;
    char* s = (char*)malloc(n);
    if (!s) return -1;
    snprintf(s, n, "%s=%s", name, value);
    /* _putenv keeps the pointer on this CRT. The leak is one string per call. */
    return _putenv(s) == 0 ? 0 : -1;
}

extern "C" int getifaddrs(void** ifap)
{
    if (ifap) *ifap = 0;
    return 0;
}
extern "C" void freeifaddrs(void* ifa) { (void)ifa; }

/* File search via kernel32. This TU is dllimport for FindFirstFileA, so these
   calls hit kernel32 even when the game image also defines FindFirstFileA. */
#include "ma_wfind.h"

static void slash_to_backslash(char* s)
{
    for (; *s; s++) if (*s == '/') *s = '\\';
}

static int is_dot_or_dotdot(const char* n)
{
    return n[0] == '.' && (n[1] == 0 || (n[1] == '.' && n[2] == 0));
}

static long filetime_unix(const FILETIME* ft)
{
    ULARGE_INTEGER u;
    u.LowPart = ft->dwLowDateTime;
    u.HighPart = ft->dwHighDateTime;
    if (u.QuadPart < 116444736000000000ULL) return 0;
    return (long)(u.QuadPart / 10000000ULL - 11644473600ULL);
}

static void fill_ma(struct MaWFind* out, const WIN32_FIND_DATAA* fd)
{
    memset(out, 0, sizeof *out);
    out->attrib = fd->dwFileAttributes;
    out->time_create = filetime_unix(&fd->ftCreationTime);
    out->time_access = filetime_unix(&fd->ftLastAccessTime);
    out->time_write = filetime_unix(&fd->ftLastWriteTime);
    out->size = fd->nFileSizeLow;
    strncpy(out->name, fd->cFileName, sizeof out->name - 1);
}

struct MaWFindHandle { HANDLE h; };

extern "C" intptr_t ma_wfind_first(const char* spec, struct MaWFind* out)
{
    if (!spec || !out || !spec[0]) return -1;
    char buf[1024];
    size_t i = 0;
    for (; spec[i] && i + 1 < sizeof buf; i++) buf[i] = spec[i];
    if (spec[i]) return -1;
    buf[i] = 0;
    slash_to_backslash(buf);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(buf, &fd);
    if (h == INVALID_HANDLE_VALUE) return -1;
    do {
        if (!is_dot_or_dotdot(fd.cFileName)) {
            fill_ma(out, &fd);
            MaWFindHandle* p = (MaWFindHandle*)malloc(sizeof *p);
            if (!p) { FindClose(h); return -1; }
            p->h = h;
            return (intptr_t)p;
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return -1;
}

extern "C" int ma_wfind_next(intptr_t handle, struct MaWFind* out)
{
    if (handle == -1 || handle == 0 || !out) return -1;
    MaWFindHandle* p = (MaWFindHandle*)handle;
    WIN32_FIND_DATAA fd;
    while (FindNextFileA(p->h, &fd)) {
        if (is_dot_or_dotdot(fd.cFileName)) continue;
        fill_ma(out, &fd);
        return 0;
    }
    return -1;
}

extern "C" int ma_wfind_close(intptr_t handle)
{
    if (handle == -1 || handle == 0) return -1;
    MaWFindHandle* p = (MaWFindHandle*)handle;
    BOOL ok = FindClose(p->h);
    free(p);
    return ok ? 0 : -1;
}

extern "C" void* ma_k32_find_first(const char* spec, void* out, unsigned outBytes)
{
    if (!spec || !out || !spec[0] || outBytes == 0) return (void*)(intptr_t)-1;
    char buf[1024];
    size_t i = 0;
    for (; spec[i] && i + 1 < sizeof buf; i++) buf[i] = spec[i];
    if (spec[i]) return (void*)(intptr_t)-1;
    buf[i] = 0;
    slash_to_backslash(buf);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(buf, &fd);
    if (h == INVALID_HANDLE_VALUE) return (void*)(intptr_t)-1;
    while (is_dot_or_dotdot(fd.cFileName)) {
        if (!FindNextFileA(h, &fd)) { FindClose(h); return (void*)(intptr_t)-1; }
    }
    unsigned n = outBytes < sizeof fd ? outBytes : (unsigned)sizeof fd;
    memcpy(out, &fd, n);
    return (void*)h;
}

extern "C" int ma_k32_find_next(void* handle, void* out, unsigned outBytes)
{
    if (!handle || handle == (void*)(intptr_t)-1 || !out) return 0;
    WIN32_FIND_DATAA fd;
    do {
        if (!FindNextFileA((HANDLE)handle, &fd)) return 0;
    } while (is_dot_or_dotdot(fd.cFileName));
    unsigned n = outBytes < sizeof fd ? outBytes : (unsigned)sizeof fd;
    memcpy(out, &fd, n);
    return 1;
}

extern "C" int ma_k32_find_close(void* handle)
{
    if (!handle || handle == (void*)(intptr_t)-1) return 0;
    return FindClose((HANDLE)handle) ? 1 : 0;
}
