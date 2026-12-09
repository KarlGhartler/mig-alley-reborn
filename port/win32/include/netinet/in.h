#ifndef MA_WIN32_NETINET_IN_H
#define MA_WIN32_NETINET_IN_H
#include <sys/socket.h>
#define IPPROTO_TCP 6
#define IPPROTO_UDP 17
#ifdef __cplusplus
extern "C" {
#endif
uint16_t ma_posix_htons(uint16_t hostshort);
uint32_t ma_posix_htonl(uint32_t hostlong);
uint16_t ma_posix_ntohs(uint16_t netshort);
uint32_t ma_posix_ntohl(uint32_t netlong);
static inline uint16_t htons(uint16_t v) { return ma_posix_htons(v); }
static inline uint32_t htonl(uint32_t v) { return ma_posix_htonl(v); }
static inline uint16_t ntohs(uint16_t v) { return ma_posix_ntohs(v); }
static inline uint32_t ntohl(uint32_t v) { return ma_posix_ntohl(v); }
#ifdef __cplusplus
}
#endif
#endif
