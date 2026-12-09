/* The compat winbase header includes <dlfcn.h> and does not call it.
   LoadLibrary for Mig.exe resources is bob_LoadLibrary, a PE parser, not dlopen. */
#ifndef MA_WIN32_DLFCN_H
#define MA_WIN32_DLFCN_H
#define RTLD_LAZY 1
#define RTLD_NOW 2
#endif
