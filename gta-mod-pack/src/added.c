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
