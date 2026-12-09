/* Two behavior presets.
   enhanced — the linux-port author's on-by-default physics and AI.
   classic  — those deviations off, including the bug fixes, so a flight
              can be compared with Rowan 1.23 / a BDG binary.
   MA_PRESET wins over ma.cfg. An MA_* variable that is already set wins
   over the preset. MA_SIM_TICK_MS is never written. */
#ifdef FF_LINUX
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ma_preset.h"

#if defined(_WIN32)
extern "C" int setenv(const char* name, const char* value, int overwrite);
#endif

enum MaSwKind {
	SW_TRUTHY = 0,   /* set and not 0 → feature on */
	SW_DISABLE = 1,  /* ma_switch_off_flag → feature off */
	SW_SPREAD = 2    /* MA_SKILL_SPREAD=0 → feature off; unset or other → on */
};

struct MaSw {
	const char* var;
	const char* enhanced; /* NULL: do not set */
	const char* classic;
	const char* on_text;
	const char* off_text;
	int kind;
};

/* Opt-in extras the author left off. Neither preset sets them. */
static const char* const k_left_off[] = {
	"MA_SHAW_STEER", "MA_SABRE_BNZ", "MA_MIG_SLASH", "MA_SABRE_CLIMB",
	"MA_SABRE_FAR_YOYO", "MA_ACL_PANIC", 0
};

static const MaSw k_sw[] = {
	{ "MA_F86E_ALLFLYING_MACH", "1", 0, "F-86E Mach 8/9", "F-86E Mach 0.85/0.97", SW_TRUTHY },
	{ "MA_MIG15_PLACARD_MACH", "1", 0, "MiG-15 Mach 0.86/0.96", "MiG-15 Mach 0.3/0.9", SW_TRUTHY },
	{ "MA_ACL_HERO", "on", 0, "ACL hero doctrine", "Rowan manoeuvres", SW_TRUTHY },
	{ "MA_SHAW", "1", 0, "Shaw layer", "Shaw off", SW_TRUTHY },
	{ "MA_AI_HUNT", "1", 0, "AI hunt", "hunt off", SW_TRUTHY },
	{ "MA_NO_SHAW_BFM", 0, "1", "Shaw BFM on when Shaw is on", "Shaw BFM off", SW_DISABLE },
	{ "MA_NO_SABRE_PERIOD", 0, "1", "Sabre period on when Shaw is on", "Sabre period off", SW_DISABLE },
	{ "MA_NO_AI_ZEROINIT", 0, "1", "AI fields zeroed", "AI fields left uninitialised", SW_DISABLE },
	{ "MA_NO_AI_HUNT", 0, 0, "hunt not forced off", "hunt forced off", SW_DISABLE },
	{ "MA_NO_SHAW", 0, 0, "Shaw not forced off", "Shaw forced off", SW_DISABLE },
	{ "MA_NO_FATIGUE", 0, "1", "fatigue on", "fatigue off", SW_DISABLE },
	{ "MA_NO_TOM", 0, "1", "theory of mind on", "theory of mind off", SW_DISABLE },
	{ "MA_NO_AI_VIS", 0, "1", "AI drops a hidden bogey", "AI sees through cover", SW_DISABLE },
	{ "MA_NO_TERRAIN_LOS", 0, "1", "terrain masks line of sight", "no terrain mask", SW_DISABLE },
	{ "MA_NO_VIS_MIGCAGE", 0, "1", "MiG cage on", "MiG cage off", SW_DISABLE },
	{ "MA_NO_VIS_MIGREAR", 0, "1", "MiG rear sector blocked", "MiG rear view open", SW_DISABLE },
	{ "MA_NO_GCI", 0, "1", "Red GCI on", "no Red GCI", SW_DISABLE },
	{ "MA_NO_SABRE_LOOKOUT", 0, "1", "Sabre lookout on", "Sabre lookout off", SW_DISABLE },
	{ "MA_NO_SUPPORT", 0, "1", "mutual support on", "mutual support off", SW_DISABLE },
	{ "MA_NO_AWARE", 0, "1", "hit awareness on", "hit awareness off", SW_DISABLE },
	{ "MA_NO_INNER", 0, "1", "inner world on", "inner world off", SW_DISABLE },
	{ "MA_NO_HEADON_GUNS", 0, "1", "head-on cannon on", "head-on cannon off", SW_DISABLE },
	{ "MA_NO_ENGINE_SEIZE", 0, "1", "engine seize on", "engine seize off", SW_DISABLE },
	{ "MA_NO_AC_DAMAGED", 0, "1", "smoking engine counts as damaged", "AircraftDamaged stub", SW_DISABLE },
	{ "MA_NO_DEADSTICK_BAIL", 0, "1", "dead-stick bail on", "dead-stick bail off", SW_DISABLE },
	{ "MA_NO_BDG_BINGO", 0, "1", "strike bingo RTB on", "strike bingo RTB off", SW_DISABLE },
	{ "MA_NO_BINGO_TICK", 0, "1", "bingo tick on", "bingo tick off", SW_DISABLE },
	{ "MA_NR23_ROWAN", 0, "1", "NR-23 at ~857 rds/min", "NR-23 at 600 rds/min", SW_DISABLE },
	{ "MA_AI_AMMO_ROWAN", 0, "1", "AI ammo spends the burst", "AI ammo one round per burst", SW_DISABLE },
	{ "MA_NO_GUNFIX", 0, "1", "N-37=1 NR-23=2", "MiG virtual guns = noGuns", SW_DISABLE },
	{ "MA_SKILL_SPREAD", 0, "0", "QM skill spread on", "one skill per flight", SW_SPREAD },
	{ "MA_NO_PADLOCK_LOS", 0, "1", "padlock releases when blocked", "padlock holds through terrain", SW_DISABLE },
	{ "MA_NO_BDG_PCENEMY", 0, "1", "BDG padlock enemy on", "BDG padlock enemy off", SW_DISABLE },
	{ "MA_NO_GROUP_DISENGAGE", 0, "1", "disengage reaches the group", "disengage on the leader only", SW_DISABLE },
};

static int truthy(const char* v)
{
	if (!v || !v[0] || (v[0] == '0' && v[1] == 0)) return 0;
	if (!strcmp(v, "off") || !strcmp(v, "OFF") || !strcmp(v, "false") || !strcmp(v, "FALSE")) return 0;
	return 1;
}

static int feature_on(const MaSw& s)
{
	const char* v = getenv(s.var);
	if (s.kind == SW_DISABLE) return !ma_switch_off_flag(s.var);
	if (s.kind == SW_SPREAD) return !(v && !strcmp(v, "0"));
	return truthy(v);
}

static void fill_unset(const char* var, const char* value)
{
	if (!value || getenv(var)) return;
	setenv(var, value, 0);
}

static int read_file_preset(const char* path, char* out, size_t outsz)
{
	FILE* f = fopen(path, "rb");
	if (!f) return 0;
	char line[256];
	int found = 0;
	while (fgets(line, sizeof line, f)) {
		char* p = line;
		while (*p == ' ' || *p == '\t') p++;
		if (*p == '#' || *p == ';' || *p == '\n' || *p == '\r' || !*p) continue;
		if (strncmp(p, "preset", 6) != 0) continue;
		p += 6;
		while (*p == ' ' || *p == '\t') p++;
		if (*p != '=') continue;
		p++;
		while (*p == ' ' || *p == '\t') p++;
		size_t n = 0;
		while (p[n] && p[n] != '\n' && p[n] != '\r' && p[n] != ' ' && p[n] != '\t' && p[n] != '#') n++;
		if (n == 0 || n + 1 > outsz) continue;
		memcpy(out, p, n);
		out[n] = 0;
		found = 1;
	}
	fclose(f);
	return found;
}

extern "C" void ma_apply_preset(void)
{
	char from_file[32];
	from_file[0] = 0;
	const char* file_used = 0;
	const char* cfg = getenv("MA_CONFIG");
	char path[512];
	if (cfg && cfg[0] && read_file_preset(cfg, from_file, sizeof from_file))
		file_used = cfg;
	if (!file_used) {
		const char* g = getenv("BOB_GAME_DIR");
		if (g && g[0]) {
			snprintf(path, sizeof path, "%s/ma.cfg", g);
			if (read_file_preset(path, from_file, sizeof from_file)) file_used = path;
		}
	}
	if (!file_used && read_file_preset("ma.cfg", from_file, sizeof from_file))
		file_used = "ma.cfg";

	const char* envp = getenv("MA_PRESET");
	const char* chosen = 0;
	const char* source = "default";
	if (envp && envp[0]) { chosen = envp; source = "MA_PRESET"; }
	else if (from_file[0]) { chosen = from_file; source = file_used ? file_used : "ma.cfg"; }

	int classic = 0;
	if (!chosen || !chosen[0] || !strcmp(chosen, "enhanced"))
		classic = 0;
	else if (!strcmp(chosen, "classic"))
		classic = 1;
	else {
		fprintf(stderr, "[preset] unknown preset '%s' from %s; using enhanced\n", chosen, source);
		classic = 0;
		source = "default";
	}
	const char* name = classic ? "classic" : "enhanced";
	fprintf(stderr, "[preset] %s (%s)\n", name, source);
	if (getenv("MA_SIM_TICK_MS"))
		fprintf(stderr, "[preset] MA_SIM_TICK_MS is set; the sim step stays on that value. Leave it unset for 20 ms.\n");

	for (unsigned i = 0; i < sizeof k_sw / sizeof k_sw[0]; i++) {
		const MaSw& s = k_sw[i];
		int had = getenv(s.var) != 0;
		fill_unset(s.var, classic ? s.classic : s.enhanced);
		const char* now = getenv(s.var);
		int on = feature_on(s);
		fprintf(stderr, "[preset] %s=%s -> %s (%s)\n",
		        s.var, now ? now : "(unset)",
		        on ? s.on_text : s.off_text,
		        had ? "env" : "preset");
	}
	for (int i = 0; k_left_off[i]; i++) {
		const char* v = getenv(k_left_off[i]);
		fprintf(stderr, "[preset] %s=%s -> %s (not part of either preset)\n",
		        k_left_off[i], v ? v : "(unset)",
		        truthy(v) ? "on" : "off");
	}
	fflush(stderr);
}

/* Display lines in the same ma.cfg. An already-set MA_WINDOW / MA_WIDTH /
   MA_HEIGHT wins, the same way an MA_* switch wins over a preset. */
static int read_file_key(const char* path, const char* key, char* out, size_t outsz)
{
	FILE* f = fopen(path, "rb");
	if (!f) return 0;
	char line[256];
	int found = 0;
	size_t klen = strlen(key);
	while (fgets(line, sizeof line, f)) {
		char* p = line;
		while (*p == ' ' || *p == '\t') p++;
		if (*p == '#' || *p == ';' || *p == '\n' || *p == '\r' || !*p) continue;
		if (strncmp(p, key, klen) != 0) continue;
		p += klen;
		while (*p == ' ' || *p == '\t') p++;
		if (*p != '=') continue;
		p++;
		while (*p == ' ' || *p == '\t') p++;
		size_t n = 0;
		while (p[n] && p[n] != '\n' && p[n] != '\r' && p[n] != ' ' && p[n] != '\t' && p[n] != '#') n++;
		if (n == 0 || n + 1 > outsz) continue;
		memcpy(out, p, n);
		out[n] = 0;
		found = 1;
	}
	fclose(f);
	return found;
}

static void fill_window_key(const char* envname, const char* key)
{
	if (getenv(envname)) return;
	char val[64];
	val[0] = 0;
	const char* cfg = getenv("MA_CONFIG");
	char path[512];
	int got = 0;
	if (cfg && cfg[0]) got = read_file_key(cfg, key, val, sizeof val);
	if (!got) {
		const char* g = getenv("BOB_GAME_DIR");
		if (g && g[0]) {
			snprintf(path, sizeof path, "%s/ma.cfg", g);
			got = read_file_key(path, key, val, sizeof val);
		}
	}
	if (!got) got = read_file_key("ma.cfg", key, val, sizeof val);
	if (got && val[0]) setenv(envname, val, 0);
}

extern "C" void ma_apply_window_cfg(void)
{
	fill_window_key("MA_WINDOW", "window");
	fill_window_key("MA_WIDTH", "width");
	fill_window_key("MA_HEIGHT", "height");
	fill_window_key("MA_RENDERER", "renderer");
	const char* w = getenv("MA_WINDOW");
	int borderless = 1;
	if (w && w[0] && (!strcmp(w, "windowed") || !strcmp(w, "window"))) borderless = 0;
	fprintf(stderr, "[window] %s", borderless ? "borderless" : "windowed");
	if (!borderless && getenv("MA_WIDTH") && getenv("MA_HEIGHT"))
		fprintf(stderr, " %sx%s", getenv("MA_WIDTH"), getenv("MA_HEIGHT"));
	else if (borderless)
		fprintf(stderr, " (desktop)");
	fprintf(stderr, "\n");
	fflush(stderr);
}
#endif
