/* BSD sockets on Winsock, so the Linux compat sources keep their calls.
   Layouts below are the natural POSIX ones. port/win32/posix_win.cpp translates. */
#ifndef MA_WIN32_SYS_SOCKET_H
#define MA_WIN32_SYS_SOCKET_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef uint32_t socklen_t;
#pragma pack(push, 8)
struct sockaddr {
    uint16_t sa_family;
    char sa_data[14];
};
struct in_addr { uint32_t s_addr; };
struct sockaddr_in {
    uint16_t sin_family;
    uint16_t sin_port;
    struct in_addr sin_addr;
    char sin_zero[8];
};
#pragma pack(pop)
#ifndef F_GETFL
#define F_GETFL 3
#define F_SETFL 4
#endif
#ifndef O_NONBLOCK
#define O_NONBLOCK 04000
#endif
#define AF_UNSPEC 0
#define AF_INET 2
#define SOCK_STREAM 1
#define SOCK_DGRAM 2
#define IPPROTO_IP 0
#define IPPROTO_TCP 6
#define IPPROTO_UDP 17
/* Linux values. posix_win.cpp maps these onto Winsock's. */
#define SOL_SOCKET 1
#define SO_REUSEADDR 2
#define SO_BROADCAST 6
#define SO_SNDBUF 7
#define SO_RCVBUF 8
#define SO_SNDTIMEO 21
#define SO_RCVTIMEO 20
#define SHUT_RD 0
#define SHUT_WR 1
#define SHUT_RDWR 2
#define MSG_NOSIGNAL 0
#ifndef INADDR_ANY
#define INADDR_ANY ((uint32_t)0x00000000)
#endif
#ifndef INADDR_LOOPBACK
#define INADDR_LOOPBACK ((uint32_t)0x7f000001)
#endif
#ifndef INADDR_BROADCAST
#define INADDR_BROADCAST ((uint32_t)0xffffffff)
#endif
#ifndef INADDR_NONE
#define INADDR_NONE ((uint32_t)0xffffffff)
#endif
int ma_posix_socket(int domain, int type, int protocol);
int ma_posix_bind(int fd, const struct sockaddr* addr, socklen_t len);
int ma_posix_connect(int fd, const struct sockaddr* addr, socklen_t len);
int ma_posix_listen(int fd, int backlog);
int ma_posix_accept(int fd, struct sockaddr* addr, socklen_t* len);
int ma_posix_shutdown(int fd, int how);
int ma_posix_getsockopt(int fd, int level, int opt, void* val, socklen_t* len);
int ma_posix_setsockopt(int fd, int level, int opt, const void* val, socklen_t len);
long ma_posix_send(int fd, const void* buf, unsigned long len, int flags);
long ma_posix_recv(int fd, void* buf, unsigned long len, int flags);
long ma_posix_sendto(int fd, const void* buf, unsigned long len, int flags, const struct sockaddr* to, socklen_t tolen);
long ma_posix_recvfrom(int fd, void* buf, unsigned long len, int flags, struct sockaddr* from, socklen_t* fromlen);
int ma_posix_getsockname(int fd, struct sockaddr* addr, socklen_t* len);
static inline int socket(int domain, int type, int protocol) { return ma_posix_socket(domain, type, protocol); }
static inline int bind(int fd, const struct sockaddr* addr, socklen_t len) { return ma_posix_bind(fd, addr, len); }
static inline int connect(int fd, const struct sockaddr* addr, socklen_t len) { return ma_posix_connect(fd, addr, len); }
static inline int listen(int fd, int backlog) { return ma_posix_listen(fd, backlog); }
static inline int accept(int fd, struct sockaddr* addr, socklen_t* len) { return ma_posix_accept(fd, addr, len); }
static inline int shutdown(int fd, int how) { return ma_posix_shutdown(fd, how); }
static inline int getsockopt(int fd, int level, int opt, void* val, socklen_t* len) { return ma_posix_getsockopt(fd, level, opt, val, len); }
static inline int setsockopt(int fd, int level, int opt, const void* val, socklen_t len) { return ma_posix_setsockopt(fd, level, opt, val, len); }
static inline long send(int fd, const void* buf, unsigned long len, int flags) { return ma_posix_send(fd, buf, len, flags); }
static inline long recv(int fd, void* buf, unsigned long len, int flags) { return ma_posix_recv(fd, buf, len, flags); }
static inline long sendto(int fd, const void* buf, unsigned long len, int flags, const struct sockaddr* to, socklen_t tolen) { return ma_posix_sendto(fd, buf, len, flags, to, tolen); }
static inline long recvfrom(int fd, void* buf, unsigned long len, int flags, struct sockaddr* from, socklen_t* fromlen) { return ma_posix_recvfrom(fd, buf, len, flags, from, fromlen); }
static inline int getsockname(int fd, struct sockaddr* addr, socklen_t* len) { return ma_posix_getsockname(fd, addr, len); }
#ifdef __cplusplus
}
#endif
#endif
