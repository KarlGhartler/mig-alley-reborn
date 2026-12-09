/* roots.dir path fields and the directory slot in fileman's pathname[].
   The retail buffer kept 70 bytes for the directory and wrote the 8.3 name
   at a fixed offset. An install path with spaces (the gamedata\landscap
   line Jason runs is 77 characters) started before the array and the
   filename byte stayed NUL, so the open was the directory itself and the
   missing-file dialog fired. */
#ifndef MA_ROOTS_H
#define MA_ROOTS_H

#include <string.h>

/* Directory text ends at this index. The 8.3 name is 16 bytes after it
   (three dwords of name plus a zero dword). 480 covers a long absolute
   install path; the old slot was 70. */
enum { MA_FILENAMEINDEX = 480 };

/* Fake long names are stored just after a 32-byte gap so the memcpy of
   the directory slot does not cover the "DIR.DIR" / "ROOTS.DIR" literals
   that live at the front of namedirdir. */
enum { MA_FAKEFILEOFFSET = 512 };

/* Copy one roots.dir path field.
   Quoted ("...") keeps the interior, including spaces; *used stops on the
   closing quote so the caller's skip-to-newline consumes it.
   Unquoted text keeps spaces and stops at CR/LF. Trailing spaces are
   dropped. *used is how far to advance src (not past avail).
   Returns the length written, not counting the NUL. */
static inline int ma_roots_take_path(const char* src, int avail, char* dst, int dstmax, int* used)
{
	int i = 0, o = 0;
	if (used) *used = 0;
	if (dst && dstmax > 0) dst[0] = 0;
	if (!src || avail <= 0 || !dst || dstmax <= 1) return 0;
	if (src[0] == '"') {
		i = 1;
		while (i < avail && src[i] != '"' && src[i] != '\n' && src[i] != '\r' && o < dstmax - 1)
			dst[o++] = src[i++];
	} else {
		while (i < avail && src[i] && src[i] != '\n' && src[i] != '\r' && o < dstmax - 1)
			dst[o++] = src[i++];
		while (o > 0 && (dst[o - 1] == ' ' || dst[o - 1] == '\t'))
			o--;
	}
	dst[o] = 0;
	if (used) *used = i;
	return o;
}

/* Place dir so it ends at slot. A trailing backslash or colon is kept;
   otherwise one backslash is added. Returns the start offset, or -1 if
   the text does not fit in front of slot. Does not write a NUL at slot. */
static inline int ma_place_dir(char* buf, int slot, const char* dir)
{
	int n, add, need, start;
	if (!buf || slot < 0 || !dir) return -1;
	n = (int)strlen(dir);
	add = (n != 0 && dir[n - 1] != '\\' && dir[n - 1] != ':') ? 1 : 0;
	need = n + add;
	if (need > slot) return -1;
	start = slot - need;
	if (n) memcpy(buf + start, dir, (size_t)n);
	if (add) buf[start + n] = '\\';
	return start;
}

#endif
