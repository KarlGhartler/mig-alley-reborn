#ifndef MA_WIN32_SYS_SELECT_H
#define MA_WIN32_SYS_SELECT_H
#include <sys/time.h>
#include <sys/socket.h>
#define FD_SETSIZE 1024
typedef struct { unsigned long fds_bits[FD_SETSIZE / (8 * sizeof(unsigned long))]; } fd_set;
#define MA_FD_BIT(n) ((unsigned long)1 << ((n) % (8 * (int)sizeof(unsigned long))))
#define MA_FD_OFF(n) ((n) / (8 * (int)sizeof(unsigned long)))
#define FD_ZERO(set) do { unsigned _i; for (_i = 0; _i < sizeof((set)->fds_bits)/sizeof(unsigned long); _i++) (set)->fds_bits[_i] = 0; } while (0)
#define FD_SET(n, set) ((set)->fds_bits[MA_FD_OFF(n)] |= MA_FD_BIT(n))
#define FD_CLR(n, set) ((set)->fds_bits[MA_FD_OFF(n)] &= ~MA_FD_BIT(n))
#define FD_ISSET(n, set) (((set)->fds_bits[MA_FD_OFF(n)] & MA_FD_BIT(n)) != 0)
#ifdef __cplusplus
extern "C" {
#endif
int ma_posix_select(int nfds, fd_set* readfds, fd_set* writefds, fd_set* exceptfds, struct timeval* timeout);
static inline int select(int nfds, fd_set* readfds, fd_set* writefds, fd_set* exceptfds, struct timeval* timeout) { return ma_posix_select(nfds, readfds, writefds, exceptfds, timeout); }
#ifdef __cplusplus
}
#endif
#endif
