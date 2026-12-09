#ifndef MA_WIN32_FNMATCH_H
#define MA_WIN32_FNMATCH_H
/* Enough of POSIX fnmatch for the port's FindFirstFile patterns (* and ?). */
#define FNM_NOMATCH 1
#define FNM_PATHNAME 2
#define FNM_CASEFOLD 16
static inline int ma_fnmatch_r(const char* pat, const char* str, int fold)
{
    while (*pat) {
        if (*pat == '*') {
            while (*pat == '*') pat++;
            if (!*pat) return 0;
            for (; *str; str++) if (ma_fnmatch_r(pat, str, fold) == 0) return 0;
            return FNM_NOMATCH;
        }
        if (!*str) return FNM_NOMATCH;
        if (*pat != '?') {
            char a = *pat, b = *str;
            if (fold) {
                if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
                if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
            }
            if (a != b) return FNM_NOMATCH;
        }
        pat++;
        str++;
    }
    return *str ? FNM_NOMATCH : 0;
}
static inline int fnmatch(const char* pat, const char* str, int flags)
{
    return ma_fnmatch_r(pat, str, (flags & FNM_CASEFOLD) != 0);
}
#endif
