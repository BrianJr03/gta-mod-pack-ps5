/* reset.c on made-up programs, whose memory is that of the real files as the ELF loader puts them down.  argv[1]: the
 * pack's folder, with the built gta-mod-pack.elf.  VICETUNER, LEONIDA, QSSR, PS5DEBUG: their real files, when there;
 * without them ViceTuner and Leonida are made up of their two texts, and VI.QSSR of its two and Leonida's. */
#include "../src/reset.h"
#include <assert.h>
#include <elf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BASE 0x200000000ull
typedef struct { Proc p; uint8_t *mem; size_t code, size; int kind, dead, hard, shy, posing; } Fake;
static Fake g[32];
static int g_n, g_game, g_game_at, g_time, g_blind, g_asked, g_no_list;
static char g_said[65536], g_order[1024];
const char ADDED_LIST[] = "/tmp/test_reset_added.txt";
long booted(void) { return 1234; }
void nap(int s) { g_time += s; }
void note(const char *t) { strcat(strcat(g_said, t), "|"); }
void tell(const char *t) { strcat(g_said, "TELL "); note(t); }
int game_open(void) { return g_game || (g_game_at && g_time >= g_game_at); }
int list_procs(Proc *out, int cap) { int n = 0; if (g_no_list) return -1; for (int i = 0; i < g_n && n < cap; ++i) if (!g[i].dead) out[n++] = g[i].p; return n; }
static Fake *by(int pid) { for (int i = 0; i < g_n; ++i) if (g[i].p.pid == pid) return &g[i]; abort(); }
int list_ranges(int pid, Range *out, int cap)
{
	Fake *f = by(pid);
	assert(cap > 4);
	if (g_blind) return -1;
	out[0] = (Range){0x10000, 0x20000, 0, 1};
	out[1] = (Range){BASE, BASE + f->code, 1, !f->shy};
	out[2] = (Range){BASE + f->code, BASE + f->size, 0, 1};
	out[3] = (Range){0x800000000, 0x800010000, 1, 0};
	return 4;
}
int read_mem(int pid, uint64_t at, void *out, size_t n)
{
	Fake *f = by(pid);
	if (at < BASE || at + n > BASE + f->size) return -1;
	memcpy(out, f->mem + (at - BASE), n);
	return 0;
}
static int runs(int kind) { for (int i = 0; i < g_n; ++i) if (!g[i].dead && g[i].kind == kind) return 1; return 0; }
int port_taken(int port) { return runs(port == REPLAY_PORT ? REPLAY : port == VIMOD_PORT ? VIMOD : PACK); }
int file_locked(const char *path) { return runs(strstr(path, "mod-shortcuts") ? SHORTCUTS : REPLAY_MENU); }
void ask_replay_to_stop(void) { ++g_asked; for (int i = 0; i < g_n; ++i) if (g[i].kind == REPLAY) g[i].dead = 1; }
int stop_proc(int pid) { Fake *f = by(pid); assert(!f->dead); sprintf(g_order + strlen(g_order), "%d ", f->kind); if (f->hard) return -1; f->dead = 1; return 0; }

static void add(const char *folder, const char *file, const char *name, int kind)
{
	char path[1024];
	snprintf(path, sizeof(path), "%s/%s", folder, file);
	FILE *in = fopen(path, "rb");
	if (!in) { perror(path); exit(1); }
	fseek(in, 0, SEEK_END);
	long n = ftell(in);
	uint8_t *raw = malloc((size_t)n);
	rewind(in);
	assert(fread(raw, 1, (size_t)n, in) == (size_t)n);
	fclose(in);
	long off = 0;
	if (kind == REPLAY_MENU) { off = 4; while (memcmp(raw + off, ELFMAG, 4)) ++off; }
	Elf64_Ehdr *e = (void *)(raw + off);
	uint8_t *copy = malloc((size_t)(n - off)); /* aligned */
	memcpy(copy, raw + off, (size_t)(n - off));
	free(raw);
	e = (void *)copy;
	Elf64_Phdr *ph = (void *)(copy + e->e_phoff);
	Fake *f = &g[g_n];
	memset(f, 0, sizeof(*f));
	for (int i = 0; i < e->e_phnum; ++i)
		if (ph[i].p_type == PT_LOAD) {
			size_t end = (ph[i].p_vaddr + ph[i].p_memsz + 0x3fff) & ~0x3fffull;
			if (ph[i].p_flags & PF_X) f->code = end;
			if (end > f->size) f->size = end;
		}
	f->mem = calloc(1, f->size);
	for (int i = 0; i < e->e_phnum; ++i)
		if (ph[i].p_type == PT_LOAD) memcpy(f->mem + ph[i].p_vaddr, copy + ph[i].p_offset, ph[i].p_filesz);
	free(copy);
	f->p.pid = 100 + g_n++;
	f->kind = kind;
	snprintf(f->p.name, sizeof(f->p.name), "%s", name);
}
/* Without the real file: its two texts in the data after a bit of code. */
static void made_up(const char *name, int kind, const char *a, const char *b)
{
	Fake *f = &g[g_n];
	memset(f, 0, sizeof(*f));
	f->code = 0x4000, f->size = 0x10000;
	f->mem = calloc(1, f->size);
	strcpy((char *)f->mem + 0x5000, a);
	strcpy((char *)f->mem + 0x6000, b);
	f->p.pid = 100 + g_n++;
	f->kind = kind;
	snprintf(f->p.name, sizeof(f->p.name), "%s", name);
}
static void real_or_made_up(const char *env, const char *name, int kind, const char *a, const char *b)
{
	if (getenv(env)) add(getenv(env)[0] == '/' ? "" : ".", getenv(env), name, kind);
	else made_up(name, kind, a, b);
}
static const char *g_parts;
static void fresh(void)
{
	for (int i = 0; i < g_n; ++i) free(g[i].mem);
	g_n = g_game = g_game_at = g_time = g_blind = g_asked = g_no_list = 0;
	g_said[0] = g_order[0] = 0;
	remove(ADDED_LIST);
	char parts[512];
	snprintf(parts, sizeof(parts), "%s/parts", g_parts);
	add(parts, "-vimodloader.elf", "payload.elf", VIMOD);
	add(parts, "-mission-replay.elf", "mission-replay.elf", REPLAY);
	add(parts, "-mission-replay.elf", "payload.elf", REPLAY_MENU);
	add(parts, "-malice.elf", "payload.elf", MALICE);
	add(parts, "gta-shortcuts.elf", "payload.elf", SHORTCUTS);
	add(g_parts, "gta-mod-pack.elf", "payload.elf", PACK);
	add(parts, "gta-sliders.elf", "payload.elf", SLIDERS);
	real_or_made_up("VICETUNER", "ViceTuner.elf", TUNER, "ViceTuner: Preset %u/%u", "/data/vicetuner/config.txt");
	real_or_made_up("LEONIDA", "leonida-ee.elf", LEONIDA, "Leonida Enhanced: ", "/data/leonida-ee/settings.txt");
	/* never ended, even with Leonida's texts in it */
	real_or_made_up("QSSR", "VI.QSSR.elf", QSSR, "[VI.QSSR] %s\n", "/data/VI-QSSR/payload.log");
	if (!getenv("QSSR")) strcpy((char *)g[g_n - 1].mem + 0x7000, "Leonida Enhanced: "), strcpy((char *)g[g_n - 1].mem + 0x8000, "/data/leonida-ee/settings.txt");
	/* not to be touched, whatever is in their memory */
	static const char *const JAILBREAK[] = {"pldmgr.elf", "elfldr.elf", "kstuff.elf", "nanodns.elf", "shadowmountplus.elf", "ftpsrv.elf", "klogsrv.elf", "nexhen.elf", "fs_cleaner.elf", "SceShellUI", "SceShellCore", "ps5debug-NG_v1.3.5."};
	for (size_t i = 0; i < sizeof(JAILBREAK) / sizeof(*JAILBREAK); ++i) add(g_parts, "gta-mod-pack.elf", JAILBREAK[i], -1), g[g_n - 1].posing = 1;
	/* by its name only when Leonida stays */
	add(g_parts, "gta-mod-pack.elf", "leonida-ee.elf", -1), g[g_n - 1].posing = 1;
	if (getenv("PS5DEBUG")) add(getenv("PS5DEBUG")[0] == '/' ? "" : ".", getenv("PS5DEBUG"), "payload.elf", -1);
	if (getenv("OTHER")) add(".", getenv("OTHER"), "payload.elf", -1);
}
static int posing_leonida(void) { return g_n - 1 - !!getenv("PS5DEBUG") - !!getenv("OTHER"); }
/* Before a reset that ends every mod: the made-up Leonida with the pack's memory would go too, and rightly. */
static void every_fresh(void) { fresh(); g[posing_leonida()].dead = 1; }
static void others_live(void) { for (int i = 0; i < g_n; ++i) assert((g[i].kind >= 0 && g[i].kind != QSSR) || !g[i].dead || i == posing_leonida()); }
static void stays_live(void) { others_live(); for (int i = 0; i < g_n; ++i) assert(g[i].kind < EVERY || !g[i].dead); }
int main(int argc, char **argv)
{
	assert(argc > 1);
	g_parts = argv[1];
	fresh();
	for (int i = 0; i < g_n; ++i) if (!g[i].posing) { int k = kind_of(g[i].p.pid, 0); if (k != g[i].kind) { printf("%d %s: %d not %d\n", i, g[i].p.name, k, g[i].kind); return 1; } }
	assert(!run_reset(0, 0, NULL) && strstr(g_said, "TELL Done.") && !strcmp(g_order, "0 1 2 3 4 5 ") && strstr(g_said, "left running: ViceTuner") && strstr(g_said, "left running: VI.QSSR")); stays_live();
	/* nothing runs */
	fresh(); for (int i = 0; i < 6; ++i) g[i].dead = 1;
	assert(!run_reset(0, 0, NULL) && strstr(g_said, "None of") && !g_order[0]); stays_live();
	/* the game is open, or is opened meanwhile */
	fresh(); g_game = 1; assert(run_reset(0, 0, NULL) == 1 && strstr(g_said, "GTA VI is open") && !g_order[0]);
	fresh(); g_game_at = 3; assert(run_reset(0, 0, NULL) == 1 && strstr(g_said, "GTA VI is open") && !g_order[0]);
	/* one that will not end */
	fresh(); g[0].hard = 1; assert(run_reset(0, 0, NULL) == 1 && strstr(g_said, "VIModLoader is still running. Restart")); stays_live();
	/* the system tells little: code that is not shown as writable, no memory map, no list */
	fresh(); for (int i = 0; i < g_n; ++i) g[i].shy = 1; assert(!run_reset(0, 0, NULL) && strstr(g_said, "Done.")); stays_live();
	fresh(); g_blind = 1; assert(run_reset(0, 0, NULL) == 1 && g_asked && strstr(g_said, "still running") && !g_order[0]); stays_live();
	fresh(); g_no_list = 1; assert(run_reset(0, 0, NULL) == 1 && !strstr(g_said, "Done"));
	fresh(); g_no_list = 1; for (int i = 0; i < 6; ++i) g[i].dead = 1; assert(!run_reset(0, 0, NULL) && strstr(g_said, "None of"));
	/* from the pack's own page: its own port is no sign of a mod */
	fresh(); assert(!run_reset(1, 0, "tuner,leonida") && strstr(g_said, "The mods are stopped.") && !strstr(g_said, "Not closed")); stays_live();

	/* every mod: GTA Sliders always, ViceTuner and Leonida when they are switched on */
	every_fresh(); assert(!run_reset(0, 1, NULL) && strstr(g_said, "TELL Done.") && !strcmp(g_order, "0 1 2 3 4 5 6 7 8 ") && strstr(g_said, "left running: VI.QSSR")); others_live();
	every_fresh(); assert(!run_reset(1, 1, "replay,sliders,tuner,leonida,x0") && !strcmp(g_order, "0 1 2 3 4 5 6 7 8 ") && strstr(g_said, "The mods are stopped.")); others_live();
	every_fresh(); assert(!run_reset(1, 1, "leonida,vimod") && !strcmp(g_order, "0 1 2 3 4 5 6 8 ") && strstr(g_said, "left running: ViceTuner")); others_live();
	every_fresh(); assert(!run_reset(1, 1, "") && !strcmp(g_order, "0 1 2 3 4 5 6 ") && strstr(g_said, "left running: Leonida")); others_live();
	every_fresh(); assert(!run_reset(1, 1, "xtuner,leonidas,tune,leonid") && !strcmp(g_order, "0 1 2 3 4 5 6 ")); others_live();
	/* only those three are running */
	every_fresh(); for (int i = 0; i < 6; ++i) g[i].dead = 1; assert(!run_reset(0, 1, NULL) && strstr(g_said, "TELL Done.") && !strcmp(g_order, "6 7 8 ")); others_live();
	/* one of them will not end: the pack can start anyway, with the one that still runs */
	every_fresh(); g[7].hard = g[8].hard = 1; assert(!run_reset(1, 1, NULL) && strstr(g_said, "Not closed: ViceTuner and Leonida.") && strstr(g_said, "could not stop ViceTuner")); others_live();
	every_fresh(); g[8].hard = 1; assert(!run_reset(0, 1, NULL) && strstr(g_said, "Done.\nNot closed: Leonida.")); others_live();
	/* the game is opened meanwhile */
	every_fresh(); g_game_at = 3; assert(run_reset(0, 1, NULL) == 1 && strstr(g_said, "GTA VI is open") && !g_order[0]); others_live();
	every_fresh(); for (int i = 0; i < g_n; ++i) g[i].shy = 1; assert(!run_reset(0, 1, NULL) && g_asked && !strcmp(g_order, "0 1 2 4 5 6 7 8 ")); others_live(); /* GTA Replay was asked */
	/* the pack, as it starts, in place of one that does not answer: that one goes too, and VI.QSSR stays */
	every_fresh(); assert(!run_reset(AT_THE_START, 1, "tuner") && strstr(g_said, "TELL The mods from before are stopped.") && !strcmp(g_order, "0 1 2 3 4 5 6 7 ") && strstr(g_said, "left running: VI.QSSR")); others_live();
	every_fresh(); g_game = 1; assert(run_reset(AT_THE_START, 1, NULL) == 1 && strstr(g_said, "then start GTA 6 Mod Manager again") && !g_order[0]);
	every_fresh(); for (int i = 0; i < 9; ++i) g[i].dead = 1; assert(!run_reset(AT_THE_START, 1, NULL) && strstr(g_said, "None of the pack's mods were running.") && !g_order[0]); others_live();
	/* the added mods that the pack started, by its list: the same from the page, at its start and from GTA Reset */
	for (int by = BY_GTA_RESET; by <= AT_THE_START; ++by) {
		every_fresh(); made_up("My Mod.elf", -1, "x", "y"); made_up("VI.QSSR.elf", -1, "x", "y"); made_up("payload.elf", -1, "x", "y");
		Added list[ADDED_MOST] = {0};
		list[0] = (Added){g[g_n - 2].p, 1}, list[1] = (Added){g[g_n - 3].p, 0}, list[2] = (Added){{g[g_n - 1].p.pid, "other.elf"}, 0}, list[3] = (Added){{4242, "gone.elf"}, 0};
		added_write(list);
		assert(!run_reset(by, 1, NULL) && !strcmp(g_order, "0 1 2 3 4 5 6 7 8 -1 "));
		assert(g[g_n - 3].dead && !g[g_n - 2].dead && !g[g_n - 1].dead && strstr(g_said, "stopped an added mod: My Mod.elf") && strstr(g_said, "left running: an added mod that is started once per PS5 session: VI.QSSR.elf"));
		added_read(list); assert(list[0].p.pid == g[g_n - 2].p.pid && list[0].keep && !list[1].p.pid && !list[2].p.pid && !list[3].p.pid);
	}
	/* picked one by one, for "Stop the mods when GTA VI closes": VI.QSSR too when asked, an added mod left when not */
	for (int q = 0; q < 2; ++q) {
		every_fresh(); made_up("My Mod.elf", -1, "x", "y"); made_up("VI.QSSR.elf", -1, "x", "y");
		Added list[ADDED_MOST] = {0};
		list[0] = (Added){g[g_n - 1].p, 1}, list[1] = (Added){g[g_n - 2].p, 0};
		added_write(list);
		Picked pick = {q ? 1u : 0u, q};
		assert(!run_reset_picked(FOR_THE_PAGE, 1, NULL, &pick) && !strcmp(g_order, q ? "0 1 2 3 4 5 6 7 8 9 -1 " : "0 1 2 3 4 5 6 7 8 "));
		assert(!g[g_n - 2].dead && strstr(g_said, "left running: an added mod, as chosen: My Mod.elf") && g[g_n - 1].dead == q);
		assert(q ? !strstr(g_said, "left running: VI.QSSR") : !!strstr(g_said, "left running: VI.QSSR"));
	}
	every_fresh(); for (int i = 0; i < g_n; ++i) if (g[i].kind == QSSR) g[i].hard = 1;
	{ Picked pick = {0, 1}; assert(!run_reset_picked(FOR_THE_PAGE, 1, NULL, &pick) && strstr(g_said, "Not closed: VI.QSSR.")); }
	/* one that will not end; an old list from before a restart of the PS5 */
	every_fresh(); made_up("My Mod.elf", -1, "x", "y"); g[g_n - 1].hard = 1;
	{ Added list[ADDED_MOST] = {{g[g_n - 1].p, 0}}; added_write(list); }
	assert(!run_reset(FOR_THE_PAGE, 0, NULL) && strstr(g_said, "TELL The pack's mods are stopped, but a mod that you added is still running."));
	every_fresh(); made_up("My Mod.elf", -1, "x", "y");
	{ FILE *f = fopen(ADDED_LIST, "w"); fprintf(f, "boot 1\n0 %d 0 My Mod.elf\n", g[g_n - 1].p.pid); fclose(f); }
	assert(!run_reset(FOR_THE_PAGE, 0, NULL) && !g[g_n - 1].dead && !strstr(g_said, "an added mod"));
	puts("reset: all ok");
	return 0;
}
