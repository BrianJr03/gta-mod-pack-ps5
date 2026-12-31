/*
 * Ends the programs that GTA 6 Mod Manager leaves running, so that it can be started again without a restart of the PS5.
 *
 * The ELF loader calls nearly everything it starts "payload.elf", so the name says too little.  A program is one of
 * ours only when two texts of that mod stand in its own image.  Leonida and ps5debug-NG are left alone: they work for
 * every new run of the game, and the pack goes on with the ones that run already.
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
};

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

/* Worth a look: a payload, and not one that has to stay. */
static int may_be_ours(const char *name)
{
	static const char *const STAYS[] = {"elfldr", "pldmgr", "payload-manager", "syscore", "leonida-ee", "ps5debug", "kstuff"};
	static const char *const OURS[] = {".elf", "vimod", "malice", "replay", "shortcuts", "mod pack", "mod-pack", "gta6 mm", "mod manager"};
	for (size_t i = 0; i < sizeof(STAYS) / sizeof(*STAYS); ++i)
		if (has(name, STAYS[i])) return 0;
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
	if (!inside && port_taken(PACK_PORT)) return MODS[PACK].name;
	if (port_taken(REPLAY_PORT)) return MODS[REPLAY].name;
	if (port_taken(VIMOD_PORT)) return MODS[VIMOD].name;
	if (file_locked(MODS[SHORTCUTS].text[1])) return MODS[SHORTCUTS].name;
	if (file_locked(MODS[REPLAY_MENU].text[1])) return MODS[REPLAY_MENU].name;
	return NULL;
}

/* How many were ended; -1: the game was opened; -2: the list of programs could not be read. */
static int stop_all(int everywhere)
{
	static Proc all[MOST];
	int kind[MOST], stopped = 0, n = list_procs(all, MOST);
	char line[160];
	if (n < 0) return -2;
	for (int i = 0; i < n; ++i) {
		kind[i] = may_be_ours(all[i].name) ? kind_of(all[i].pid, everywhere) : -1;
		if (!has(all[i].name, ".elf") && kind[i] < 0) continue;
		snprintf(line, sizeof(line), "runs: %d %s%s%s", all[i].pid, all[i].name, kind[i] < 0 ? "" : " = ", kind[i] < 0 ? "" : MODS[kind[i]].name);
		note(line);
	}
	for (int k = 0; k < KINDS; ++k)
		for (int i = 0; i < n; ++i) {
			if (kind[i] != k) continue;
			if (game_open()) return -1;
			int bad = stop_proc(all[i].pid);
			snprintf(line, sizeof(line), "%s %s (%d)", bad ? "could not stop" : "stopped", MODS[k].name, all[i].pid);
			note(line);
			stopped += !bad;
		}
	return stopped;
}

int run_reset(int inside)
{
	const char *OPENED = inside ? "GTA VI is open. Save, close the game, then stop the mods again." : "GTA VI is open. Save, close the game, then start GTA Reset again.";
	const char *left = NULL;
	char line[256];
	int stopped = 0;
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
		int now = stop_all(go == 2);
		if (now == -1) {
			tell(OPENED);
			return 1;
		}
		if (now == -2) note("the list of programs could not be read");
		else stopped += now;
		for (int i = 0; i < 10 && (left = still_there(inside)); ++i) nap(1);
		if (!left && now != -2) break;
	}
	if (left) {
		snprintf(line, sizeof(line), "%s is still running. Restart the PS5 this time.", left);
		tell(line);
		return 1;
	}
	if (inside) {
		tell("The mods are stopped. You can start them again.");
		return 0;
	}
	snprintf(line, sizeof(line), "%s\nStart GTA 6 Mod Manager now, and open GTA VI when it says so.", stopped ? "Done." : "None of the pack's mods were running.");
	tell(line);
	return 0;
}
