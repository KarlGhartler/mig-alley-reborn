#ifndef MA_WIN32_NETDB_H
#define MA_WIN32_NETDB_H
#include <sys/socket.h>
#ifdef __cplusplus
extern "C" {
#endif
struct hostent {
    char* h_name;
    char** h_aliases;
    int h_addrtype;
    int h_length;
    char** h_addr_list;
};
#define h_addr h_addr_list[0]
struct addrinfo {
    int ai_flags;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
    socklen_t ai_addrlen;
    struct sockaddr* ai_addr;
    char* ai_canonname;
    struct addrinfo* ai_next;
};
#define AI_PASSIVE 1
int ma_posix_getaddrinfo(const char* node, const char* service, const struct addrinfo* hints, struct addrinfo** res);
void ma_posix_freeaddrinfo(struct addrinfo* res);
struct hostent* ma_posix_gethostbyname(const char* name);
static inline int getaddrinfo(const char* node, const char* service, const struct addrinfo* hints, struct addrinfo** res) { return ma_posix_getaddrinfo(node, service, hints, res); }
static inline void freeaddrinfo(struct addrinfo* res) { ma_posix_freeaddrinfo(res); }
static inline struct hostent* gethostbyname(const char* name) { return ma_posix_gethostbyname(name); }
#ifdef __cplusplus
}
#endif
#endif
