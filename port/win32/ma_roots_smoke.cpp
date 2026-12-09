/* Resolves a roots.dir path the way a retail install names landscap:
   an absolute directory with spaces and a trailing backslash, then DIR.DIR.
   No game data. The temp tree is created here. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
/* SRC/compat/windows.h shadows the real header on the smoke target's include
   path, so declare the CRT mkdir directly. */
extern "C" int _mkdir(const char*);
static int ma_mkdir(const char* p) { return _mkdir(p); }
#else
#include <sys/stat.h>
#include <unistd.h>
static int ma_mkdir(const char* p) { return mkdir(p, 0755); }
#endif

#include "ma_roots.h"
#include "ma_horplus.h"

static int g_fail;

static void expect(int cond, const char* msg)
{
	if (cond) return;
	fprintf(stderr, "FAIL %s\n", msg);
	g_fail++;
}

static void test_parser(void)
{
	char dst[512];
	int used = -1;
	const char* spaced = "E:\\GAMES\\90s flight sims\\Mig Alley\\ports\\mig-alley-reborn\\gamedata\\landscap\\\n";
	int n = ma_roots_take_path(spaced, (int)strlen(spaced), dst, (int)sizeof dst, &used);
	expect(n == 76, "unquoted landscap path length");
	expect(strcmp(dst, "E:\\GAMES\\90s flight sims\\Mig Alley\\ports\\mig-alley-reborn\\gamedata\\landscap\\") == 0,
		"unquoted path keeps spaces and trailing backslash");
	expect(used == 76 && spaced[used] == '\n', "unquoted consume stops before newline");

	const char* quoted = "\"E:\\GAMES\\90s flight sims\\gamedata\\landscap\\\"\n";
	n = ma_roots_take_path(quoted, (int)strlen(quoted), dst, (int)sizeof dst, &used);
	expect(strcmp(dst, "E:\\GAMES\\90s flight sims\\gamedata\\landscap\\") == 0, "quoted path");
	expect(quoted[used] == '"', "quoted consume stops on the closing quote");

	const char* dot = ".\\\n";
	n = ma_roots_take_path(dot, (int)strlen(dot), dst, (int)sizeof dst, &used);
	expect(strcmp(dst, ".\\") == 0, "dot path");

	const char* trail = "landscap\\   \n";
	n = ma_roots_take_path(trail, (int)strlen(trail), dst, (int)sizeof dst, &used);
	expect(strcmp(dst, "landscap\\") == 0, "trailing spaces trimmed");
	expect(trail[used] == '\n', "trimmed path still consumes the spaces");
	(void)n;
}

static void test_slot(void)
{
	const char* dir = "E:\\GAMES\\90s flight sims\\Mig Alley\\ports\\mig-alley-reborn\\gamedata\\landscap\\";
	char buf[MA_FILENAMEINDEX + 16];
	memset(buf, 0xA5, sizeof buf);
	int start = ma_place_dir(buf, MA_FILENAMEINDEX, dir);
	expect(start >= 0, "76-char directory fits in the filename slot");
	expect(start == MA_FILENAMEINDEX - 76, "directory is right-aligned to the slot");
	memcpy(buf + MA_FILENAMEINDEX, "DIR.DIR", 8);
	expect(strcmp(buf + start, "E:\\GAMES\\90s flight sims\\Mig Alley\\ports\\mig-alley-reborn\\gamedata\\landscap\\DIR.DIR") == 0,
		"filename sits immediately after the directory");
	expect(ma_place_dir(buf, 70, dir) < 0, "the old 70-byte slot rejects this path");
	expect(ma_place_dir(buf, MA_FILENAMEINDEX, "C:\\MIG\\") >= 0, "a short retail root still fits");
}

static void test_horplus(void)
{
	double fh, vt;
	ma_horplus(0.414213562, 0.75, &fh, &vt);
	expect(fh > 0.41 && fh < 0.42, "4:3 horizontal tangent is unchanged");
	expect(vt > 0.31 && vt < 0.32, "4:3 vertical tangent is 0.75 of the horizontal");
	double wide_h, wide_v;
	ma_horplus(0.414213562, 1080.0 / 2560.0, &wide_h, &wide_v);
	expect(wide_v > 0.31 && wide_v < 0.32, "2560x1080 keeps the 4:3 vertical tangent");
	expect(wide_h > fh * 1.7 && wide_h < fh * 1.85, "2560x1080 widens the horizontal tangent");
}

static void test_open_spaces(void)
{
	char got[16];
#ifdef _WIN32
	const char* dir = "ma_roots_tmp\\90s flight sims";
	const char* land = "ma_roots_tmp\\90s flight sims\\landscap";
	const char* file = "ma_roots_tmp\\90s flight sims\\landscap\\DIR.DIR";
#else
	const char* dir = "ma_roots_tmp/90s flight sims";
	const char* land = "ma_roots_tmp/90s flight sims/landscap";
	const char* file = "ma_roots_tmp/90s flight sims/landscap/DIR.DIR";
#endif
	ma_mkdir("ma_roots_tmp");
	ma_mkdir(dir);
	ma_mkdir(land);
	FILE* f = fopen(file, "wb");
	expect(f != NULL, "create DIR.DIR under a path with spaces");
	if (f) { fputs("ok", f); fclose(f); }
	f = fopen(file, "rb");
	expect(f != NULL, "reopen DIR.DIR under a path with spaces");
	if (f) {
		size_t n = fread(got, 1, sizeof got - 1, f);
		got[n] = 0;
		fclose(f);
		expect(strcmp(got, "ok") == 0, "DIR.DIR contents");
	}
	remove(file);
}

int main(void)
{
	test_parser();
	test_slot();
	test_horplus();
	test_open_spaces();
	if (g_fail) {
		fprintf(stderr, "%d failure(s)\n", g_fail);
		return 1;
	}
	fprintf(stderr, "ma_roots_smoke ok\n");
	return 0;
}
