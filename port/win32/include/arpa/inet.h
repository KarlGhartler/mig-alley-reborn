#ifndef MA_WIN32_ARPA_INET_H
#define MA_WIN32_ARPA_INET_H
#include <netinet/in.h>
#ifdef __cplusplus
extern "C" {
#endif
uint32_t ma_posix_inet_addr(const char* cp);
char* ma_posix_inet_ntoa(struct in_addr in);
int ma_posix_inet_pton(int af, const char* src, void* dst);
const char* ma_posix_inet_ntop(int af, const void* src, char* dst, socklen_t size);
static inline uint32_t inet_addr(const char* cp) { return ma_posix_inet_addr(cp); }
static inline char* inet_ntoa(struct in_addr in) { return ma_posix_inet_ntoa(in); }
static inline int inet_pton(int af, const char* src, void* dst) { return ma_posix_inet_pton(af, src, dst); }
static inline const char* inet_ntop(int af, const void* src, char* dst, socklen_t size) { return ma_posix_inet_ntop(af, src, dst, size); }
#ifdef __cplusplus
}
#endif
#endif
