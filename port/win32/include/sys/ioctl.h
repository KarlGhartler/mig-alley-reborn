#ifndef MA_WIN32_SYS_IOCTL_H
#define MA_WIN32_SYS_IOCTL_H
#define FIONBIO 0x5421
#ifdef __cplusplus
extern "C" {
#endif
int ioctl(int fd, unsigned long request, ...);
#ifdef __cplusplus
}
#endif
#endif
