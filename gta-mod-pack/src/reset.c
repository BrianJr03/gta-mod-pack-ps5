/*
 * Ends the programs that GTA 6 Mod Manager leaves running, so that it can be started again without a restart of the PS5.
 *
 * The ELF loader calls nearly everything it starts "payload.elf", so the name says too little.  A program is one of
 * ours only when two texts of that mod stand in its own image.  GTA Sliders, ViceTuner and Leonida work for every new run
 * of the game, so they are only ended when asked to (`every`).  The jailbreak is never touched, and neither is
 * ps5debug-NG: it lives inside the system's SceShellCore.  VI.QSSR is left alone unless it is picked: its code comes
 * from Leonida's, so it holds one of Leonida's texts.
 */
#include "reset.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define CHUNK 0x10000
#define OVERLAP 64
#define LOOK_AT 0x180000 /* the texts are within this much of the start of the image */

/* In the order in which they are ended: the pack first, or it would go on starting mods.  The pack's file has all the
 * others in it and GTA Replay's has its menu, so what comes first here also wins. */
static const struct { const char *name, *text[2]; } MODS[KINDS] = {
	[PACK] = {"GTA 6 Mod Manager", {"The mods are being started already", "/data/gta-mod-pack/start.log"}},
	[MALICE] = {"Malice", {"Malice Menu is loading.", "/data/malice_loader.log"}},
	[SHORTCUTS] = {"GTA Shortcuts", {"It is already running. Hold L1", "/data/mod-shortcuts/loader.lock"}},
	[REPLAY] = {"GTA Replay", {"GTA Replay has stopped.", "/data/mission-replay/replay.log"}},
	[REPLAY_MENU] = {"GTA Replay's menu", {"another loader is already running; exiting", "/data/replay-menu/loader.lock"}},
	[VIMOD] = {"VIModLoader", {"vp loader: buscando eboot.bin", "VIModLoader is already running."}},
	[SLIDERS] = {"GTA Sliders", {"GTA Sliders has stopped.", "/data/body-sliders/"}},
	[TUNER] = {"ViceTuner", {"ViceTuner: ", "/data/vicetuner/"}},
	[LEONIDA] = {"Leonida", {"Leonida Enhanced: ", "/data/leonida-ee/"}},
	[QSSR] = {"VI.QSSR", {"[VI.QSSR] ", "/data/VI-QSSR"}},
};
/* The pack's ids of those that the next Start loads again, when they are switched on. */
#ifdef RESET_SOURCE /* which reset this is: the pack and GTA Reset must carry the same */
static const char SOURCE_MARK[] __attribute__((used)) = "GTA-RESET-SOURCE=" RESET_SOURCE;
#endif
static const char *const ON_ID[KINDS] = {[TUNER] = "tuner", [LEONIDA] = "leonida"};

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

/* Worth a look: a payload, and not one that has to stay.  The jailbreak's are named, so that they are not even looked at,
 * and so is Leonida unless it is to be ended. */
int stays_by_name(const char *name)
{
	static const char *const STAYS[] = {"elfldr", "pldmgr", "payload-manager", "syscore", "shellcore", "shellui", "kstuff", "ps5debug", "nanodns", "shadowmount", "ftpsrv", "klogsrv", "nexhen", "fs_cleaner"};
	for (size_t i = 0; i < sizeof(STAYS) / sizeof(*STAYS); ++i)
		if (has(name, STAYS[i])) return 1;
	return 0;
}
static int may_be_ours(const char *name, int every)
{
	static const char *const OURS[] = {".elf", "vimod", "malice", "replay", "shortcuts", "sliders", "vicetuner", "leonida", "mod pack", "mod-pack", "gta6 mm", "mod manager"};
	if (stays_by_name(name)) return 0;
	if (!every && has(name, "leonida-ee")) return 0;
	for (size_t i = 0; i < sizeof(OURS) / sizeof(*OURS); ++i)
		if (has(name, OURS[i])) return 1;
	return 0;
}

static int holds(const uint8_t *data, size_t n, const char *text)
{
	size_t len = strlen(text);
	const uint8_t *end = data + n;
	for (const uint8_t *p = data; (size_t)(end - p) >= len && (p = memchr(p, text[0], (size_t)(end - p) - len + 1)); ++p)
		if (!memcmp(p, text, len)) return 1;
	return 0;
}

static int look_at(int pid, uint64_t at, uint64_t end)
{
	static uint8_t data[OVERLAP + CHUNK];
	unsigned seen[KINDS] = {0};
	size_t kept = 0;
	while (at < end) {
		size_t n = end - at > CHUNK ? CHUNK : (size_t)(end - at);
		if (read_mem(pid, at, data + kept, n)) break;
		n += kept;
		for (int k = 0; k < KINDS; ++k)
			for (int i = 0; i < 2; ++i)
				if (!(seen[k] >> i & 1) && holds(data, n, MODS[k].text[i])) seen[k] |= 1u << i;
		at += n - kept;
		kept = n < OVERLAP ? n : OVERLAP;
		memmove(data, data + n - kept, kept);
	}
	if (seen[PACK] == 3) return PACK; /* its image, with this file in it, holds VI.QSSR's texts too */
	if (seen[QSSR] == 3) return QSSR; /* before Leonida, whose texts it may hold */
	for (int k = 0; k < KINDS; ++k)
		if (seen[k] == 3) return k;
	return -1;
}

/* The ELF loader puts an image down in one piece: code that can also be written, then the data with the texts.
 * `everywhere` also looks at code that can't be written, which takes longer. */
int kind_of(int pid, int everywhere)
{
	static Range all[4096];
	int n = list_ranges(pid, all, 4096);
	for (int i = 0; i < n; ++i) {
		if (!all[i].runs || (!all[i].writes && !everywhere)) continue;
		uint64_t end = all[i].end;
		for (int k = i + 1; k < n && all[k].start == end; ++k) end = all[k].end;
		if (end - all[i].start > LOOK_AT) end = all[i].start + LOOK_AT;
		int kind = look_at(pid, all[i].start, end);
		if (kind >= 0) return kind;
	}
	return -1;
}

/* The same things that keep the pack or a mod from starting a second time.  NULL: all free. */
static const char *still_there(int inside)
{
	if (inside != FOR_THE_PAGE && port_taken(PACK_PORT)) return MODS[PACK].name;
	if (port_taken(REPLAY_PORT)) return MODS[REPLAY].name;
	if (port_taken(VIMOD_PORT)) return MODS[VIMOD].name;
	if (file_locked(MODS[SHORTCUTS].text[1])) return MODS[SHORTCUTS].name;
	if (file_locked(MODS[REPLAY_MENU].text[1])) return MODS[REPLAY_MENU].name;
	return NULL;
}

/* Whether `id` is one of the ids, with commas between them, in `on`. */
static int is_on(const char *on, const char *id)
{
	size_t n = strlen(id);
	if (!on) return 1;
	for (const char *at = on; *at; at += strcspn(at, ",")) {
		at += *at == ',';
		if (!strncmp(at, id, n) && strchr(",\r\n", at[n])) return 1;
	}
	return 0;
}

/* Of those after EVERY, the ones that could not be ended: they don't keep the pack from starting. */
static char g_stuck[96];

/* How many were ended; -1: the game was opened; -2: the list of programs could not be read.  `wanted`: one bit for each
 * kind that is to be ended. */
static int stop_all(int everywhere, unsigned wanted, int every)
{
	static Proc all[MOST];
	int kind[MOST], stopped = 0, n = list_procs(all, MOST);
	char line[160];
	if (n < 0) return -2;
	g_stuck[0] = 0;
	for (int i = 0; i < n; ++i) {
		kind[i] = may_be_ours(all[i].name, every) ? kind_of(all[i].pid, everywhere) : -1;
		if (!has(all[i].name, ".elf") && kind[i] < 0) continue;
		snprintf(line, sizeof(line), "runs: %d %s%s%s", all[i].pid, all[i].name, kind[i] < 0 ? "" : " = ", kind[i] < 0 ? "" : MODS[kind[i]].name);
		note(line);
	}
	for (int k = 0; k < KINDS; ++k)
		for (int i = 0; i < n; ++i) {
			if (kind[i] != k) continue;
			if (!(wanted >> k & 1)) {
				snprintf(line, sizeof(line), "left running: %s (%d)", MODS[k].name, all[i].pid);
				note(line);
				continue;
			}
			if (game_open()) return -1;
			int bad = stop_proc(all[i].pid);
			snprintf(line, sizeof(line), "%s %s (%d)", bad ? "could not stop" : "stopped", MODS[k].name, all[i].pid);
			note(line);
			stopped += !bad;
			if (bad && k >= EVERY && !strstr(g_stuck, MODS[k].name)) {
				size_t at = strlen(g_stuck);
				snprintf(g_stuck + at, sizeof(g_stuck) - at, "%s%s", at ? " and " : "", MODS[k].name);
			}
		}
	return stopped;
}

void added_read(Added *out)
{
	char line[128];
	long boot = 0, now = booted();
	memset(out, 0, sizeof(*out) * ADDED_MOST);
	FILE *f = fopen(ADDED_LIST, "r");
	if (!f) return;
	if (now > 0 && fgets(line, sizeof(line), f) && sscanf(line, "boot %ld", &boot) == 1 && boot == now)
		while (fgets(line, sizeof(line), f)) {
			int i, pid, keep, at = 0;
			line[strcspn(line, "\r\n")] = 0;
			if (sscanf(line, "%d %d %d %n", &i, &pid, &keep, &at) != 3 || i < 0 || i >= ADDED_MOST || pid <= 1 || !at) continue;
			out[i].p.pid = pid, out[i].keep = !!keep;
			snprintf(out[i].p.name, sizeof(out[i].p.name), "%s", line + at);
		}
	fclose(f);
}
void added_write(const Added *in)
{
	FILE *f = fopen(ADDED_LIST, "w");
	if (!f) return;
	fprintf(f, "boot %ld\n", booted());
	for (int i = 0; i < ADDED_MOST; ++i)
		if (in[i].p.pid) fprintf(f, "%d %d %d %s\n", i, in[i].p.pid, in[i].keep, in[i].p.name);
	fclose(f);
}

const char *switched_on(const char *path, char *line, int cap)
{
	FILE *f = fopen(path, "r");
	const char *on = NULL;
	while (f && !on && fgets(line, cap, f))
		if (!strncmp(line, "on=", 3)) {
			line[strcspn(line, "\r\n")] = 0;
			on = line + 3;
		}
	if (f) fclose(f);
	return on;
}

/* Whether Payload Manager's list has a file of `word` that the pack's Start would take. */
static int listed(const char *list, const char *word)
{
	static const char KEY[] = "\"filename\"";
	char file[256];
	for (const char *at = list; at && (at = strstr(at, KEY)); ) {
		at += sizeof(KEY) - 1;
		at += strspn(at, " :");
		if (*at++ != '"') continue;
		size_t n = strcspn(at, "\"");
		snprintf(file, sizeof(file), "%.*s", (int)(n < sizeof(file) ? n : sizeof(file) - 1), at);
		if (file[0] != '-' && has(file, word) && !has(file, "openleonida")) return 1;
	}
	return 0;
}

const char *reset_on(const char *on, const char *list, char *out, size_t cap)
{
	snprintf(out, cap, "%s", on ? on : "tuner,leonida");
	for (int k = EVERY; k < KINDS; ++k) {
		if (!ON_ID[k] || listed(list, k == TUNER ? "vicetuner" : "leonida")) continue;
		char *at = out;
		size_t n = strlen(ON_ID[k]);
		while ((at = strstr(at, ON_ID[k]))) {
			if ((at == out || at[-1] == ',') && strchr(",", at[n])) {
				memmove(at, at + n + (at[n] == ','), strlen(at + n + (at[n] == ',')) + 1);
				continue;
			}
			at += n;
		}
	}
	return out;
}

/* The added mods that the pack started and that still run, by the same number and name: how many could not be ended, or
 * -1 when the game was opened.  `stopped` counts the others. */
static int stop_added(int *stopped, const Picked *pick)
{
	static Added all[ADDED_MOST];
	static Proc now[512];
	char line[160];
	int bad = 0, n = list_procs(now, 512);
	added_read(all);
	if (n < 0) return 0;
	for (int i = 0; i < ADDED_MOST; ++i) {
		int runs = 0;
		for (int k = 0; k < n && !runs; ++k) runs = now[k].pid == all[i].p.pid && !strcmp(now[k].name, all[i].p.name);
		if (!all[i].p.pid) continue;
		if (!runs) {
			all[i].p.pid = 0;
			continue;
		}
		if (pick ? !(pick->added >> i & 1) : all[i].keep) {
			if (all[i].keep) snprintf(line, sizeof(line), "left running: an added mod that is started once per PS5 session: %s (%d)", all[i].p.name, all[i].p.pid);
			else snprintf(line, sizeof(line), "left running: an added mod, as chosen: %s (%d)", all[i].p.name, all[i].p.pid);
			note(line);
			continue;
		}
		if (game_open()) {
			added_write(all);
			return -1;
		}
		int no = stop_proc(all[i].p.pid);
		snprintf(line, sizeof(line), "%s an added mod: %s (%d)", no ? "could not stop" : "stopped", all[i].p.name, all[i].p.pid);
		note(line);
		if (no) ++bad;
		else all[i].p.pid = 0, ++*stopped;
	}
	added_write(all);
	return bad;
}

int run_reset(int inside, int every, const char *on) { return run_reset_picked(inside, every, on, NULL); }
int run_reset_picked(int inside, int every, const char *on, const Picked *pick)
{
	unsigned wanted = ((1u << EVERY) - 1) | (pick && pick->qssr ? 1u << QSSR : 0);
	for (int k = EVERY; k < KINDS && every; ++k)
		if (k != QSSR && (!ON_ID[k] || is_on(on, ON_ID[k]))) wanted |= 1u << k;
	static const char *const OPEN[] = {"GTA VI is open. Save, close the game, then start GTA Reset again.", "GTA VI is open. Save, close the game, then stop the mods again.", "GTA VI is open. Save, close the game, then start GTA 6 Mod Manager again."};
	const char *OPENED = OPEN[inside];
	const char *left = NULL;
	char line[256];
	int stopped = 0;
	g_stuck[0] = 0;
	if (game_open()) {
		tell(OPENED);
		return 1;
	}
	tell("Stopping the mods. Don't open GTA VI yet.");
	nap(5); /* what belongs to one run of the game ends by itself */
	for (int go = 0; go < 3; ++go) {
		if (game_open()) {
			tell(OPENED);
			return 1;
		}
		/* With the game closed it has nothing to put back, so this is only for when it was not recognised. */
		if (go && port_taken(REPLAY_PORT)) ask_replay_to_stop();
		int now = stop_all(go == 2, wanted, every);
		if (now == -1) {
			tell(OPENED);
			return 1;
		}
		if (now == -2) note("the list of programs could not be read");
		else stopped += now;
		for (int i = 0; i < 10 && (left = still_there(inside)); ++i) nap(1);
		if (!left && now != -2 && !g_stuck[0]) break;
	}
	if (left) {
		snprintf(line, sizeof(line), "%s is still running. Restart the PS5 this time.", left);
		tell(line);
		return 1;
	}
	int stuck = stop_added(&stopped, pick);
	if (stuck < 0) {
		tell(OPENED);
		return 1;
	}
	if (stuck) {
		tell("The pack's mods are stopped, but a mod that you added is still running. Restart the PS5 before you start it again.");
		return 0;
	}
	char kept[160] = "";
	if (g_stuck[0]) snprintf(kept, sizeof(kept), "\nNot closed: %s. The next Start keeps using what still runs.", g_stuck);
	if (inside == AT_THE_START) {
		snprintf(line, sizeof(line), "%s%s", stopped ? "The mods from before are stopped." : "None of the pack's mods were running.", kept);
		tell(line);
		return 0;
	}
	if (inside) {
		snprintf(line, sizeof(line), "The mods are stopped. You can start them again.%s", kept);
		tell(line);
		return 0;
	}
	snprintf(line, sizeof(line), "%s%s\nStart GTA 6 Mod Manager now, and open GTA VI when it says so.", stopped ? "Done." : "None of the pack's mods were running.", kept);
	tell(line);
	return 0;
}
