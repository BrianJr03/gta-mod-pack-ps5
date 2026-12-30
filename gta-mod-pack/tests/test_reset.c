/* reset.c on made-up programs, whose memory is that of the real files as the ELF loader puts them down. */
#include "../src/reset.h"
#include <assert.h>
#include <elf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BASE 0x200000000ull
typedef struct { Proc p; uint8_t *mem; size_t code, size; int kind, dead, hard, shy; } Fake;
static Fake g[32];
static int g_n, g_game, g_game_at, g_time, g_blind, g_asked, g_no_list;
static char g_said[16384], g_order[1024];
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
static const char *g_parts;
static void fresh(void)
{
	for (int i = 0; i < g_n; ++i) free(g[i].mem);
	g_n = g_game = g_game_at = g_time = g_blind = g_asked = g_no_list = 0;
	g_said[0] = g_order[0] = 0;
	char parts[512];
	snprintf(parts, sizeof(parts), "%s/parts", g_parts);
	add(parts, "-vimodloader.elf", "payload.elf", VIMOD);
	add(parts, "-mission-replay.elf", "mission-replay.elf", REPLAY);
	add(parts, "-mission-replay.elf", "payload.elf", REPLAY_MENU);
	add(parts, "-malice.elf", "payload.elf", MALICE);
	add(parts, "gta-shortcuts.elf", "payload.elf", SHORTCUTS);
	add(g_parts, "gta-mod-pack.elf", "payload.elf", PACK);
	/* not to be touched, whatever is in their memory */
	add(g_parts, "gta-mod-pack.elf", "pldmgr.elf", -1);
	add(g_parts, "gta-mod-pack.elf", "elfldr.elf", -1);
	add(g_parts, "gta-mod-pack.elf", "leonida-ee.elf", -1);
	add(g_parts, "gta-mod-pack.elf", "SceShellUI", -1);
	if (getenv("OTHER")) add(".", getenv("OTHER"), "payload.elf", -1);
}
static void others_live(void) { for (int i = 0; i < g_n; ++i) assert(g[i].kind >= 0 || !g[i].dead); }
int main(int argc, char **argv)
{
	assert(argc > 1);
	g_parts = argv[1];
	fresh();
	for (int i = 0; i < g_n; ++i) if (i < 6 || i > 9) { int k = kind_of(g[i].p.pid, 0); if (k != g[i].kind) { printf("%d: %d not %d\n", i, k, g[i].kind); return 1; } }
	assert(!run_reset(0) && strstr(g_said, "TELL Done.") && !strcmp(g_order, "0 1 2 3 4 5 ")); others_live();
	/* nothing runs */
	fresh(); for (int i = 0; i < 6; ++i) g[i].dead = 1;
	assert(!run_reset(0) && strstr(g_said, "None of") && !g_order[0]); others_live();
	/* the game is open, or is opened meanwhile */
	fresh(); g_game = 1; assert(run_reset(0) == 1 && strstr(g_said, "GTA VI is open") && !g_order[0]);
	fresh(); g_game_at = 3; assert(run_reset(0) == 1 && strstr(g_said, "GTA VI is open") && !g_order[0]);
	/* one that will not end */
	fresh(); g[0].hard = 1; assert(run_reset(0) == 1 && strstr(g_said, "VIModLoader is still running. Restart")); others_live();
	/* the system tells little: code that is not shown as writable, no memory map, no list */
	fresh(); for (int i = 0; i < g_n; ++i) g[i].shy = 1; assert(!run_reset(0) && strstr(g_said, "Done.")); others_live();
	fresh(); g_blind = 1; assert(run_reset(0) == 1 && g_asked && strstr(g_said, "still running") && !g_order[0]); others_live();
	fresh(); g_no_list = 1; assert(run_reset(0) == 1 && !strstr(g_said, "Done"));
	fresh(); g_no_list = 1; for (int i = 0; i < 6; ++i) g[i].dead = 1; assert(!run_reset(0) && strstr(g_said, "None of"));
	/* from the pack's own page: its own port is no sign of a mod */
	fresh(); assert(!run_reset(1) && strstr(g_said, "The mods are stopped."));
	puts("reset: all ok");
	return 0;
}
