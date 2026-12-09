/* Preset helpers. A disable-flag (MA_NO_*, MA_*_ROWAN) is active when set to
   anything other than 0, off, false, or no. Unset means the flag is not active,
   which is how an explicit MA_NO_FATIGUE=0 overrides a classic preset that
   would otherwise set it to 1. */
#ifndef MA_PRESET_H
#define MA_PRESET_H
#include <stdlib.h>
#include <string.h>
static inline int ma_switch_off_flag(const char* name)
{
	const char* v = getenv(name);
	if (!v || !v[0]) return 0;
	if (v[0] == '0' && v[1] == 0) return 0;
	if (!strcmp(v, "off") || !strcmp(v, "OFF") || !strcmp(v, "false") || !strcmp(v, "FALSE")
	    || !strcmp(v, "no") || !strcmp(v, "NO")) return 0;
	return 1;
}
#endif
