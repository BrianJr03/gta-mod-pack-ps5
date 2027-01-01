/*
 * ViceTuner, Leonida, VIModLoader, GTA Replay, the game with a save loaded, ps5debug-NG, Malice, GTA Shortcuts, GTA Sliders: this is
 * the order that was tested, and the page can change it.  With the waits between them that together.py has.  ViceTuner, Leonida and ps5debug-NG are the ones in Payload Manager's list;
 * ViceTuner may be missing there.  It goes before Leonida, as Leonida's README asks.
 */
#include "order.h"
#include "added.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define NAME 512

static int has(const char *text, const char *word)
{
	size_t n = strlen(word);
	for (; *text; ++text) {
		size_t i = 0;
		while (i < n && tolower((unsigned char)text[i]) == word[i]) ++i;
		if (i == n) return 1;
	}
	return 0;
}

/* `p` is at the opening quote; returns what follows the closing one, NULL at the end of the text. */
static const char *json_string(const char *p, char *out, size_t cap)
{
	size_t n = 0;
	for (++p; *p && *p != '"'; ++p) {
		unsigned c = (unsigned char)*p;
		if (c == '\\') {
			c = (unsigned char)*++p;
			if (!c) return NULL;
			if (c == 'n') c = '\n';
			else if (c == 't') c = '\t';
			else if (c == 'u') {
				char hex[5] = {0};
				for (int i = 0; i < 4; ++i)
					if (!isxdigit((unsigned char)(hex[i] = p[1 + i]))) return NULL;
				p += 4;
				c = (unsigned)strtoul(hex, NULL, 16);
				if (c > 127) c = '?';
			}
		}
		if (n + 1 < cap) out[n++] = (char)c;
	}
	if (cap) out[n] = 0;
	return *p ? p + 1 : NULL;
}

/* 3.10 is newer than 3.9 */
static int newer(const char *a, const char *b)
{
	while (*a && *b) {
		if (isdigit((unsigned char)*a) && isdigit((unsigned char)*b)) {
			char *enda, *endb;
			unsigned long x = strtoul(a, &enda, 10), y = strtoul(b, &endb, 10);
			if (x != y) return x > y;
			a = enda, b = endb;
			continue;
		}
		if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) break;
		++a, ++b;
	}
	return (unsigned char)*a > (unsigned char)*b;
}

/* The normal payload called `word` in Payload Manager's list; of several the newest.  How many there were. */
int pick_payload(const char *json, const char *word, char *slot, size_t slot_cap, char *name, size_t name_cap)
{
	static char files[8][NAME], slots[8][NAME];
	char text[NAME], key[32] = "";
	int depth = 0, found = 0, value = 0;
	name[0] = slot[0] = 0;
	for (const char *p = json; p && *p;) {
		if (*p == '"') {
			p = json_string(p, text, sizeof(text));
			if (!p) break;
			if (!value) snprintf(key, sizeof(key), "%.31s", text);
			else if (depth < 8 && !strcmp(key, "filename")) snprintf(files[depth], NAME, "%s", text);
			else if (depth < 8 && !strcmp(key, "slot")) snprintf(slots[depth], NAME, "%s", text);
			continue;
		}
		if (*p == ':') value = 1;
		if (*p == ',' || *p == '{' || *p == '}' || *p == '[' || *p == ']') value = 0;
		if (*p == '{' && ++depth < 8) files[depth][0] = slots[depth][0] = 0;
		if (*p == '}') {
			if (depth > 0 && depth < 8 && slots[depth][0] && files[depth][0] != '-' && has(files[depth], word) && !has(files[depth], "openleonida")) {
				if (!found++ || newer(files[depth], name)) {
					snprintf(name, name_cap, "%s", files[depth]);
					snprintf(slot, slot_cap, "%s", slots[depth]);
				}
			}
			if (depth > 0) --depth;
		}
		++p;
	}
	return found;
}

int read_payloads(const char *json, Listed *out, int cap)
{
	Listed at[8];
	char text[NAME], key[32] = "";
	int depth = 0, n = 0, value = 0;
	for (const char *p = json; p && *p && n < cap;) {
		if (*p == '"') {
			p = json_string(p, text, sizeof(text));
			if (!p) break;
			if (!value) snprintf(key, sizeof(key), "%.31s", text);
			else if (depth > 0 && depth < 8) {
				Listed *l = &at[depth];
				if (!strcmp(key, "slot") && strlen(text) < sizeof(l->slot)) snprintf(l->slot, sizeof(l->slot), "%.127s", text);
				if (!strcmp(key, "filename") && strlen(text) < sizeof(l->file)) snprintf(l->file, sizeof(l->file), "%.127s", text);
				if (!strcmp(key, "name")) snprintf(l->name, sizeof(l->name), "%.63s", text);
				if (!strcmp(key, "author")) snprintf(l->author, sizeof(l->author), "%.63s", text);
				if (!strcmp(key, "version")) snprintf(l->version, sizeof(l->version), "%.31s", text);
				/* '?' may stand for a letter that json_string() could not keep: then the path is not known. */
				if (!strcmp(key, "path") && *text == '/' && !strchr(text, '?') && strlen(text) < sizeof(l->path)) snprintf(l->path, sizeof(l->path), "%.383s", text);
			}
			continue;
		}
		if (*p == ':') value = 1;
		if (strchr(",{}[]", *p)) value = 0;
		if (*p == '{' && ++depth < 8) memset(&at[depth], 0, sizeof(*at));
		if (*p == '}') {
			if (depth > 0 && depth < 8 && at[depth].slot[0] && at[depth].file[0]) out[n++] = at[depth];
			if (depth > 0) --depth;
		}
		++p;
	}
	return n;
}
/* How much of a file's name is the mod's: without ".elf" and the version. */
static size_t stem(const char *file)
{
	size_t n = strlen(file);
	if (n > 4 && file[n - 4] == '.') n -= 4;
	for (size_t i = 1; i + 1 < n; ++i)
		if (strchr("-_. ", file[i]) && isdigit((unsigned char)file[i + 1 + (tolower((unsigned char)file[i + 1]) == 'v')])) return i;
	return n;
}
int find_listed(const Listed *all, int n, const char *slot, const char *file)
{
	int best = -1;
	for (int i = 0; i < n; ++i)
		if (!strcmp(all[i].slot, slot)) return i;
	for (int i = 0; i < n; ++i)
		if (stem(file) == stem(all[i].file) && !strncasecmp(file, all[i].file, stem(file)) && (best < 0 || newer(all[i].file, all[best].file))) best = i;
	return best;
}
int file_gone(const char *path)
{
	struct stat st;
	return path && *path == '/' && stat(path, &st) && (errno == ENOENT || errno == ENOTDIR);
}
int is_ours(const char *file)
{
	static const char *const OURS[] = {"mod pack", "mod-pack", "mod_pack", "modpack", "gta6 mm", "gta6-mm", "gta6_mm", "gta6mm", "gta 6 mm", "mod manager", "mod-manager", "gta reset", "gta-reset", "gta_reset", "leonida", "vicetuner", "ps5debug", "vimod", "malice", "mission-replay", "gta replay", "gta-replay",
	    "shortcuts", "sliders", "elfldr", "pldmgr", "payload-manager", "kstuff"};
	for (size_t i = 0; i < sizeof(OURS) / sizeof(*OURS); ++i)
		if (has(file, OURS[i])) return 1;
	return 0;
}

/* What follows "key": in the text; NULL when it is not there. */
static const char *json_value(const char *json, const char *key)
{
	char quoted[64];
	snprintf(quoted, sizeof(quoted), "\"%s\"", key);
	const char *p = json ? strstr(json, quoted) : NULL;
	if (!p) return NULL;
	p += strlen(quoted);
	p += strspn(p, " \t\r\n");
	return *p == ':' ? p + 1 + strspn(p + 1, " \t\r\n") : NULL;
}
static int json_true(const char *json, const char *key)
{
	const char *v = json_value(json, key);
	return v && (!strncmp(v, "true", 4) || *v == '1' || !strncmp(v, "\"1\"", 3) || !strncmp(v, "\"true\"", 6));
}

/* `needed`: without it the pack stops, and says so. */
static int start_listed(const char *slot, const char *name, int needed)
{
	char path[NAME * 3 + 32] = "/loadpayload:", line[NAME + 64];
	size_t n = strlen(path);
	for (const unsigned char *c = (const unsigned char *)slot; *c && n + 4 < sizeof(path); ++c)
		if (isalnum(*c) || strchr("/_.-~", *c)) path[n++] = (char)*c;
		else n += (size_t)snprintf(path + n, sizeof(path) - n, "%%%02X", *c);
	path[n] = 0;
	int bad = !web(MANAGER, 1, path);
	snprintf(line, sizeof(line), !bad ? "started %s" : needed ? "Stopped: Payload Manager could not start %s." : "Payload Manager could not start %s", name);
	(bad && needed ? tell : note)(line);
	return bad;
}
static int start_ours(int which, const char *name)
{
	char line[128];
	int bad = start_elf(which);
	snprintf(line, sizeof(line), bad ? "%s could not be started" : "started %s", name);
	note(line);
	return bad;
}

/* An entry of Autoload that would put a second one of ours into the game. */
static int in_the_way(void)
{
	const char *config = web(MANAGER, 0, "/get_config");
	if (!config) {
		tell("Stopped: Payload Manager does not answer. Open it and start this again.");
		return 1;
	}
	if (!json_true(config, "AUTOLOAD_ENABLED")) return 0;
	const char *list = json_value(config, "AUTOLOAD_LIST");
	static char entries[0x4000];
	if (!list || *list != '"' || !json_string(list, entries, sizeof(entries))) return 0;
	for (char *e = strtok(entries, ","); e; e = strtok(NULL, ","))
		if (has(e, "vimod") || has(e, "malice") || has(e, "replay") || has(e, "openleonida") || has(e, "shortcuts")) {
			char line[NAME + 128];
			snprintf(line, sizeof(line), "Stopped: take %.200s out of Payload Manager's Autoload, then restart the PS5.", e + strspn(e, " "));
			tell(line);
			return 1;
		}
	return 0;
}

/* What a mod that does not go in is called at the end.  It never stops the ones after it. */
static char g_missing[512];
static void missing(int mod, const char *name, const char *why)
{
	mod_is(mod, S_FAILED);
	char line[256];
	size_t n = strlen(g_missing);
	snprintf(line, sizeof(line), "%s: %s", name, why);
	note(line);
	snprintf(g_missing + n, sizeof(g_missing) - n, "%s%s", n ? ", " : "", name);
}

/* Until GTA Replay is in the game: the save is loaded then too.  0; 1 when it gave up, which it does in the world only;
 * -1 when it ended, or never answered. */
static int wait_for_replay(void)
{
	char last[256] = "", text[256];
	for (int quiet = 0;;) {
		const char *state = web(REPLAY, 0, "/state");
		if (!state) {
			if (++quiet > 20) return -1;
			nap(3);
			continue;
		}
		quiet = 0;
		if (json_true(state, "world")) return 0;
		const char *said = json_value(state, "text");
		if (said && *said == '"' && json_string(said, text, sizeof(text)) && strcmp(text, last)) {
			snprintf(last, sizeof(last), "%s", text);
			(has(text, "vimodloader is done") ? tell : note)(text);
		}
		if (!strncmp(last, "Stopped:", 8)) return 1;
		nap(3);
	}
}

/* Without GTA Replay there is nobody to say when the save is loaded.  Malice looks for that itself, for two minutes. */
static void wait_for_game(void)
{
	while (!game_open()) nap(3);
	nap(60);
}

/* GTA Sliders hooks nothing and waits for the world itself, so it could start at any time.  After "Ready" is how it was
 * tested.  It is not held back for long when the game stays paused.  One that runs already gives way to it. */
static void let_shortcuts_settle(void)
{
	nap(10); /* its new log */
	for (int waited = 0; waited < 180 && game_open() && !shortcuts_settled(); waited += 3) nap(3);
}

/* Once GTA Replay was started: until it is in, or not. */
static void replay_went(int *replay, int *waits)
{
	*waits = 0;
	if (!*replay) *replay = wait_for_replay();
	if (*replay) {
		missing(M_REPLAY, "GTA Replay", *replay > 0 ? "did not go in" : "ended");
		return;
	}
	note("GTA Replay is in the game");
	mod_is(M_REPLAY, S_RUNS);
}

static int start_debugger(const char *slot, const char *name)
{
	if (port_open(DEBUGGER)) return 0;
	if (start_listed(slot, name, 0)) return -1;
	for (int i = 0; i < 15; ++i) {
		nap(2);
		if (port_open(DEBUGGER)) return 0;
	}
	return -1;
}

/* Malice gives up after two minutes when the save is not loaded or the game stands still.  Nothing was changed then, so
 * it gets another go.  After any other refusal it does not.  0: it is in.  1: it is not.  -1: the game closed. */
static int run_malice(void)
{
	for (int go = 0; go < 4; ++go) {
		if (start_ours(ELF_MALICE, "Malice")) return 1;
		int state = MALICE_WAITS;
		for (int waited = 0; waited < 360; waited += 3) {
			state = malice_state();
			if (state == MALICE_READY) return 0;
			if (!game_open()) return -1;
			if (state == MALICE_FAILED || (state == MALICE_AGAIN && waited >= 150)) break;
			nap(3);
		}
		if (state != MALICE_AGAIN) return 1;
		note("Malice gave up waiting: once more");
	}
	return 1;
}

/* Switched off, but it runs. */
static void stays(int mod, const char *name)
{
	char line[128];
	snprintf(line, sizeof(line), "%s is switched off, but runs since before", name);
	note(line);
	mod_is(mod, S_STAYS);
}

static struct { const Extra *at; int n; Listed *list; int listed; } g_extra;
/* VI.QSSR waits for every new run of the game by itself, and is to be started only once per PS5 session. */
int once_per_session(const char *file, const char *slot) { return has(file, "qssr") || has(slot, "qssr"); }
/* One that was added.  It never holds back the rest. */
static void run_extra(int mod)
{
	const Extra *x = g_extra.at;
	while (x < g_extra.at + g_extra.n && x->mod != mod) ++x;
	if (x == g_extra.at + g_extra.n) return;
	int once = once_per_session(x->file, x->slot);
	if (added_runs(x->index) || (once && qssr_runs())) {
		note(once ? "VI.QSSR runs already: it is not started again" : "an added mod runs already");
		mod_is(mod, S_RUNS);
		return;
	}
	int at = find_listed(g_extra.list, g_extra.listed, x->slot, x->file);
	if (at < 0) {
		missing(mod, x->name, "is not in Payload Manager's list");
		return;
	}
	if (file_gone(g_extra.list[at].path)) {
		char line[640];
		snprintf(line, sizeof(line), "%s: its file is gone from %s, so it is left out", x->name, g_extra.list[at].path);
		note(line);
		missing(mod, x->name, "its file is gone");
		return;
	}
	mod_is(mod, S_STARTING);
	added_before();
	if (start_listed(g_extra.list[at].slot, g_extra.list[at].file, 0)) missing(mod, x->name, "could not be started");
	else mod_is(mod, S_RUNS);
	nap(5);
	added_after(x->index, once);
}
static int extra_is_on(int mod)
{
	for (int i = 0; i < g_extra.n; ++i)
		if (g_extra.at[i].mod == mod) return 1;
	return 0;
}

int run_order(const int *on, const int *order, const Extra *extra, int extras)
{
	static Listed all[192];
	int did_any = 0; /* one of the pack's, which only "Stop the mods" ends */
	char leonida[NAME], leonida_name[NAME], debug[NAME], debug_name[NAME], tuner[NAME], tuner_name[NAME], line[640];
	int follow = on[M_REPLAY], in_game = 0; /* is there one for after the save is loaded? */
	g_extra.at = extra, g_extra.n = extras, g_extra.list = all, g_extra.listed = 0;
	for (const int *m = order; *m >= 0; ++m) {
		if (*m == M_GAME) in_game = 1;
		else follow |= in_game && (*m < MODS ? on[*m] : extra_is_on(*m));
	}

	/* All of this before anything is started. */
	if (port_open(VIMOD_LOCK) || port_open(REPLAY)) {
		tell("Stopped: VIModLoader or GTA Replay is running already. Stop the mods first.");
		return LEFT;
	}
	if (game_open()) {
		tell("Stopped: GTA VI is open. Save, close it and start the mods again.");
		return REFUSED;
	}
	if (in_the_way()) return REFUSED;
	const char *list = web(MANAGER, 0, "/list_payloads");
	if (!list) {
		tell("Stopped: Payload Manager's list could not be read. Open it and start the mods again.");
		return REFUSED;
	}
	g_extra.listed = read_payloads(list, all, 192);
	int leonidas = pick_payload(list, "leonida", leonida, sizeof(leonida), leonida_name, sizeof(leonida_name));
	int debuggers = pick_payload(list, "ps5debug", debug, sizeof(debug), debug_name, sizeof(debug_name));
	int tuners = pick_payload(list, "vicetuner", tuner, sizeof(tuner), tuner_name, sizeof(tuner_name));
	const char *running = web(MANAGER, 0, "/processes_list");
	int leonida_runs = running && has(running, "leonida"), tuner_runs = running && has(running, "vicetuner");
	if (running && has(running, "shortcuts")) {
		tell("Stopped: GTA Shortcuts is running already. Stop the mods first.");
		return LEFT;
	}
	int no_leonida = on[M_LEONIDA] && !leonidas && !leonida_runs, no_debug = on[M_MALICE] && !debuggers && !port_open(DEBUGGER);
	if (no_leonida || no_debug) {
		snprintf(line, sizeof(line), "Stopped: %s is not in Payload Manager's list. Add it there first, or switch %s off.", no_leonida ? "Leonida" : "ps5debug-NG", no_leonida ? "Leonida" : "Malice Menu");
		tell(line);
		return REFUSED;
	}
	if (leonidas > 1 || debuggers > 1 || tuners > 1) note("more than one in the list: the newest name is used");
	if (on[M_VIMOD] && data_mode_on()) {
		tell("Stopped: VIModLoader's \"datos\" setting could not be written.");
		return REFUSED;
	}

	tell("Starting the mods. Don't open GTA VI yet.");
	g_missing[0] = 0;
	if (!on[M_SLIDERS] && port_open(SLIDERS_PAGE)) {
		note("GTA Sliders is switched off, but runs since before: asked it to stop");
		web(SLIDERS_PAGE, 1, "/stop");
	}
	int replay = -1, replay_waits = 0, shortcuts = 1, settled = 0, did_leonida = 0;
	in_game = 0;
	for (const int *step = order; *step >= 0; ++step) {
		int m = *step;
		if (m < MODS ? on[m] : m > M_GAME && extra_is_on(m)) {
			if (!shortcuts && !settled && in_game) { /* what follows GTA Shortcuts waits until that is in */
				let_shortcuts_settle();
				settled = 1;
			}
		}
		switch (m) {
		case M_TUNER:
			if (!on[m]) {
				if (tuner_runs) stays(m, "ViceTuner");
			} else if (tuner_runs) {
				note("ViceTuner is running already");
				mod_is(m, S_RUNS);
			} else if (!tuners) {
				note("ViceTuner is not in the list: without it");
				mod_is(m, S_OFF);
			} else {
				if (leonida_runs || did_leonida) note("ViceTuner goes after Leonida this time");
				mod_is(m, S_STARTING);
				if (start_listed(tuner, tuner_name, 0)) missing(m, "ViceTuner", "could not be started");
				else mod_is(m, S_RUNS);
				nap(5);
			}
			break;
		case M_LEONIDA:
			if (!on[m]) {
				if (leonida_runs) stays(m, "Leonida");
			} else if (leonida_runs) {
				note("Leonida is running already");
				mod_is(m, S_RUNS);
			} else {
				mod_is(m, S_STARTING);
				if (start_listed(leonida, leonida_name, !did_any)) {
					if (did_any) { /* no way back to "nothing was started" */
						missing(m, "Leonida", "could not be started");
						break;
					}
					mod_is(m, S_FAILED);
					return REFUSED;
				}
				did_leonida = 1;
				nap(8);
				mod_is(m, S_RUNS);
			}
			break;
		case M_VIMOD:
			if (!on[m]) break;
			mod_is(m, S_STARTING);
			did_any = 1;
			if (start_ours(ELF_VIMOD, "VIModLoader")) missing(m, "VIModLoader", "could not be started");
			else mod_is(m, S_RUNS);
			nap(8);
			break;
		case M_REPLAY:
			if (!on[m]) break;
			mod_is(m, S_STARTING);
			did_any = 1;
			if (!start_ours(ELF_REPLAY, "GTA Replay"))
				for (int i = 0; i < 15 && replay; ++i) {
					nap(2);
					replay = web(REPLAY, 0, "/state") ? 0 : -1;
				}
			replay_waits = 1;
			if (in_game) replay_went(&replay, &replay_waits);
			break;
		case M_GAME:
			if (!follow) {
				tell("Open GTA VI now.");
				note("done");
				return g_missing[0] ? PART : DONE;
			}
			mod_is(m, S_STARTING);
			tell("Open GTA VI now and load your save.\nThe other mods follow by themselves.");
			in_game = did_any = 1;
			if (replay_waits) replay_went(&replay, &replay_waits);
			if (replay < 0) wait_for_game();
			nap(10);
			mod_is(m, S_RUNS);
			break;
		case M_MALICE: {
			if (!on[m]) break;
			mod_is(M_DEBUG, S_STARTING);
			int bad = start_debugger(debug, debug_name);
			mod_is(M_DEBUG, bad ? S_FAILED : S_RUNS);
			if (!bad) mod_is(m, S_STARTING);
			int malice = bad ? 1 : run_malice();
			if (malice < 0) {
				mod_is(m, S_FAILED);
				tell("Stopped: GTA VI closed. Stop the mods before you try again.");
				return CLOSED;
			}
			if (malice) missing(m, "Malice", "did not get ready");
			else {
				note("Malice is ready");
				mod_is(m, S_RUNS);
			}
			break;
		}
		case M_SHORTCUTS:
			if (!on[m]) break;
			mod_is(m, S_STARTING);
			did_any = 1;
			shortcuts = start_ours(ELF_SHORTCUTS, "GTA Shortcuts");
			if (shortcuts) missing(m, "GTA Shortcuts", "could not be started");
			break;
		case M_SLIDERS:
			if (!on[m]) break;
			did_any = 1;
			if (start_ours(ELF_SLIDERS, "GTA Sliders")) missing(m, "GTA Sliders", "could not be started");
			else mod_is(m, S_RUNS);
			break;
		case M_DEBUG: break; /* with Malice */
		default: run_extra(m);
		}
	}
	if (!shortcuts) mod_is(M_SHORTCUTS, S_RUNS); /* it says "Ready" on the screen itself */
	if (g_missing[0]) {
		snprintf(line, sizeof(line), "Not loaded this time: %s.\nThe other mods keep running.", g_missing);
		tell(line);
		return PART;
	}
	note("done");
	return DONE;
}
