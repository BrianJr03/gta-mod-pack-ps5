#include "added.h"
#include "panel.h"
#include "reset.h"
#include <stdio.h>
#include <string.h>

_Static_assert(ADDED == ADDED_MOST, "added.h and reset.h");
const char ADDED_LIST[] = LOG_DIR "/added.txt";

#define ALL 512
static Proc g_old[ALL], g_now[ALL];
static int g_olds;

static int find(const Proc *all, int n, const Proc *one)
{
	for (int i = 0; i < n; ++i)
		if (all[i].pid == one->pid && !strcmp(all[i].name, one->name)) return 1;
	return 0;
}
void added_before(void) { g_olds = list_procs(g_old, ALL); }
/* Only when exactly one payload is new is it surely this one. */
void added_after(int i, int keep)
{
	static Added all[ADDED];
	int n = list_procs(g_now, ALL), news = 0;
	Proc is = {0};
	for (int k = 0; k < n && g_olds >= 0; ++k) {
		size_t len = strlen(g_now[k].name);
		if (len < 4 || strcmp(g_now[k].name + len - 4, ".elf") || find(g_old, g_olds, &g_now[k])) continue;
		if (!news++) is = g_now[k];
	}
	if (news != 1) is.pid = 0;
	added_read(all);
	all[i].p = is, all[i].keep = keep;
	added_write(all);
}
int added_runs(int i)
{
	static Added all[ADDED];
	added_read(all);
	return all[i].p.pid && find(g_now, list_procs(g_now, ALL), &all[i].p);
}
void added_forget(int i)
{
	static Added all[ADDED];
	added_read(all);
	if (!all[i].p.pid) return;
	all[i].p.pid = 0;
	added_write(all);
}

/* Never looked into: the jailbreak's own programs. */
static int may_be_qssr(const char *name)
{
	static const char *const STAYS[] = {"elfldr", "pldmgr", "payload-manager", "syscore", "shellcore", "shellui", "kstuff", "ps5debug", "nanodns", "shadowmount", "ftpsrv", "klogsrv", "nexhen", "fs_cleaner"};
	for (size_t i = 0; i < sizeof(STAYS) / sizeof(*STAYS); ++i)
		if (strcasestr(name, STAYS[i])) return 0;
	return strcasestr(name, ".elf") || strcasestr(name, "qssr");
}
static void stuck_on(char *stuck, size_t cap, const char *name)
{
	size_t at = strlen(stuck);
	if (!strstr(stuck, name)) snprintf(stuck + at, cap - at, "%s%s", at ? " and " : "", name);
}
int added_stop(unsigned which, int qssr, char *stuck, size_t cap)
{
	static Added all[ADDED];
	char line[160];
	int n = list_procs(g_now, ALL);
	stuck[0] = 0;
	added_read(all);
	for (int i = 0; i < ADDED && n >= 0; ++i) {
		if (!(which >> i & 1) || !all[i].p.pid) continue;
		if (!find(g_now, n, &all[i].p)) {
			all[i].p.pid = 0;
			continue;
		}
		if (game_open()) {
			added_write(all);
			return -1;
		}
		int no = stop_proc(all[i].p.pid);
		snprintf(line, sizeof(line), "%s an added mod, as asked when GTA VI closes: %s (%d)", no ? "could not stop" : "stopped", all[i].p.name, all[i].p.pid);
		note(line);
		if (no) stuck_on(stuck, cap, all[i].p.name);
		else all[i].p.pid = 0;
	}
	added_write(all);
	/* Started by hand, so not in the list: known by its texts, as the reset knows it. */
	for (int i = 0; qssr && qssr_runs() && i < n; ++i) {
		if (!may_be_qssr(g_now[i].name) || kind_of(g_now[i].pid, 0) != QSSR) continue;
		if (game_open()) return -1;
		int no = stop_proc(g_now[i].pid);
		snprintf(line, sizeof(line), "%s VI.QSSR, as asked when GTA VI closes (%d)", no ? "could not stop" : "stopped", g_now[i].pid);
		note(line);
	}
	for (int i = 0; qssr && i < 3 && qssr_runs(); ++i) nap(1);
	if (qssr && qssr_runs()) stuck_on(stuck, cap, "VI.QSSR");
	return 0;
}
