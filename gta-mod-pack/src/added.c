#include "added.h"
#include "reset.h"
#include <stdio.h>
#include <string.h>

#define ALL 512
static Proc g_old[ALL], g_now[ALL], g_is[ADDED]; /* pid 0: not known */
static int g_olds;

static int find(const Proc *all, int n, const Proc *one)
{
	for (int i = 0; i < n; ++i)
		if (all[i].pid == one->pid && !strcmp(all[i].name, one->name)) return 1;
	return 0;
}
void added_before(void) { g_olds = list_procs(g_old, ALL); }
/* Only when exactly one payload is new is it surely this one. */
void added_after(int i)
{
	int n = list_procs(g_now, ALL), news = 0;
	g_is[i].pid = 0;
	if (g_olds < 0) return;
	for (int k = 0; k < n; ++k) {
		size_t len = strlen(g_now[k].name);
		if (len < 4 || strcmp(g_now[k].name + len - 4, ".elf") || find(g_old, g_olds, &g_now[k])) continue;
		if (!news++) g_is[i] = g_now[k];
	}
	if (news != 1) g_is[i].pid = 0;
}
int added_runs(int i)
{
	return g_is[i].pid && find(g_now, list_procs(g_now, ALL), &g_is[i]);
}
int added_stop(void)
{
	int bad = 0;
	char line[96];
	for (int i = 0; i < ADDED; ++i) {
		if (!added_runs(i)) {
			g_is[i].pid = 0;
			continue;
		}
		if (game_open()) return bad + 1;
		int no = stop_proc(g_is[i].pid);
		snprintf(line, sizeof(line), "%s an added mod: %s (%d)", no ? "could not stop" : "stopped", g_is[i].name, g_is[i].pid);
		note(line);
		if (no) ++bad;
		else g_is[i].pid = 0;
	}
	return bad;
}
