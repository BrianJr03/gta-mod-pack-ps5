/*
 * The control page on port 9895, for the PS5's own browser and for a computer.  This thread answers the page.  A second
 * one starts the mods (order.c) or stops them (reset.c), only one at a time.  All that the page shows is kept here, so
 * loading it again changes nothing, and a second "Start" is refused.
 */
#include "panel.h"
#include "added.h"
#include "closed.h"
#include "order.h"
#include "update.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

int run_reset(int inside, int every, const char *on); /* reset.h */
typedef struct { unsigned added; int qssr; } Picked;
int run_reset_picked(int inside, int every, const char *on, const Picked *pick);
const char *reset_on(const char *on, const char *list, char *out, size_t cap);

#define NAMES 8
#define NAME_LEN 64
enum { IDLE, STARTING, RUNNING, STOPPING, LEFTOVER, PHASES };
static const char *const PHASE[PHASES] = {"idle", "starting", "running", "stopping", "left"};
static const char *const ID[MODS + 1] = {"replay", "sliders", "shortcuts", "vimod", "malice", "leonida", "tuner", "debug", "game"};
static const char *const STATE[] = {"off", "next", "starting", "runs", "failed", "stays"};
/* The look, the same on the TV and on a computer.  The first of each is the one a new or older settings file gets. */
static const char *const LAYOUT[] = {"start", "launcher"};
static const char *const THEME[] = {"teal", "neon", "blue", "ember"};
#define LAYOUTS ((int)(sizeof(LAYOUT) / sizeof(*LAYOUT)))
#define THEMES ((int)(sizeof(THEME) / sizeof(*THEME)))
enum { X0 = M_GAME + 1, ALL = X0 + ADDED, LISTED = 192 }; /* the added ones are X0, X0 + 1, ... */
typedef struct { int on[ALL], order[ALL]; } Choice; /* order: ends with -1 */
typedef struct { char name[NAME_LEN]; Choice c; } Profile;
/* No slot: free.  port: of its web page, 0 when nobody said.  path: where Payload Manager last said its file is, not saved. */
typedef struct { char slot[128], file[128], name[64], path[384]; int port; } Added;

static struct {
	Added added[ADDED];                    /* the settings */
	Choice now, ran;
	int by_itself, profiles, layout, theme;
	int stop_on_close, also[ADDED];        /* "Stop the mods when GTA VI closes", and the added ones that it ends */
	Profile profile[NAMES];
	int phase, state[ALL], listed[ALL], tuner_runs;
	char says[512];
} g;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t g_worker;
static int g_has_worker;
static _Atomic int g_end;
static _Atomic int g_every; /* Reset, not "Stop the mods": also the ones that stay for every game */
static _Atomic int g_before; /* mods of an earlier run were found at the start: Stop does what Reset does */
static _Atomic int g_after_game; /* this stop is the one for "Stop the mods when GTA VI closes" */
static __thread int g_is_worker;
#define LOCKED(what) do { pthread_mutex_lock(&g_lock); what; pthread_mutex_unlock(&g_lock); } while (0)

void panel_says(const char *text) { LOCKED(snprintf(g.says, sizeof(g.says), "%s", text)); }
void mod_is(int mod, int state) { LOCKED(g.state[mod] = state); }
void panel_may_end(void)
{
	if (g_is_worker && g_end) pthread_exit(NULL);
}

/* ---- what is on, and in which order */

/* The order that was tested. */
static const int CORE[] = {M_TUNER, M_LEONIDA, M_VIMOD, M_REPLAY, M_GAME, M_DEBUG, M_MALICE, M_SHORTCUTS, M_SLIDERS};
#define CORES ((int)(sizeof(CORE) / sizeof(*CORE)))

static const char *id_of(int m)
{
	static const char *const X[ADDED] = {"x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10", "x11"};
	return m < X0 ? ID[m] : X[m - X0];
}
static int is_there(int m) { return m < X0 || g.added[m - X0].slot[0]; }
/* The next id of a list with commas; -1: none known by that name; -2: the end. */
static int next_id(const char **text)
{
	size_t n = strcspn(*text, ",\r\n");
	const char *at = *text;
	if (!n && !**text) return -2;
	*text += n;
	if (**text) ++*text;
	for (int m = 0; m < ALL; ++m)
		if (is_there(m) && n == strlen(id_of(m)) && !strncmp(at, id_of(m), n)) return m;
	return -1;
}
static void read_ids(const char *text, int *on)
{
	memset(on, 0, sizeof(int) * ALL);
	for (int m; (m = next_id(&text)) != -2;)
		if (m >= 0 && m != M_GAME) on[m] = 1;
	on[M_DEBUG] = on[M_MALICE]; /* it is there for Malice only */
}
static void put_after(int *order, int *n, int m, int before_it) /* before_it -1: first of all */
{
	int at = 0;
	for (int i = 0; i < *n; ++i)
		if (order[i] == before_it) at = i + 1;
	memmove(order + at + 1, order + at, sizeof(int) * (size_t)(*n - at));
	order[at] = m;
	++*n;
}
/* Whatever the text says, all are in it once.  Malice comes after the game, with ps5debug-NG right before it.  The pack's
 * own ones that are not in the text go to their usual place, and added ones to the end. */
static void read_order(const char *text, int *order)
{
	int n = 0, seen[ALL] = {0};
	for (int m; (m = next_id(&text)) != -2;)
		if (m >= 0 && m != M_DEBUG && !(m == M_MALICE && !seen[M_GAME]) && !seen[m]++) order[n++] = m;
	for (int c = 0, last = -1; c < CORES; ++c) {
		if (CORE[c] == M_DEBUG) continue;
		if (!seen[CORE[c]]) put_after(order, &n, CORE[c], last);
		last = CORE[c];
	}
	int game = 0, malice = 0;
	for (int i = 0; i < n; ++i)
		if (order[i] == M_GAME) game = i;
		else if (order[i] == M_MALICE) malice = i;
	put_after(order, &n, M_DEBUG, order[malice > 0 ? malice - 1 : game]);
	for (int i = 0; i < ADDED; ++i)
		if (is_there(X0 + i) && !seen[X0 + i]) order[n++] = X0 + i;
	while (n < ALL) order[n++] = -1;
}
static int is_usual(const Choice *c) /* of the ones that are on */
{
	int at = 0;
	for (int i = 0; i < ALL && c->order[i] >= 0; ++i) {
		int m = c->order[i], k = 0;
		if (m >= X0 || (m != M_GAME && !c->on[m])) continue;
		while (CORE[k] != m) ++k;
		if (k < at) return 0;
		at = k;
	}
	return 1;
}
static const char *write_order(const int *order, char *out, size_t cap)
{
	size_t n = 0;
	out[0] = 0;
	for (int i = 0; i < ALL && order[i] >= 0; ++i)
		if (n < cap) n += (size_t)snprintf(out + n, cap - n, "%s%s", n ? "," : "", id_of(order[i]));
	return out;
}
static const char *write_ids(const int *on, char *out, size_t cap)
{
	size_t n = 0;
	out[0] = 0;
	for (int m = 0; m < ALL; ++m)
		if (on[m] && n < cap) n += (size_t)snprintf(out + n, cap - n, "%s%s", n ? "," : "", id_of(m));
	return out;
}
/* After one was added or taken away. */
static void tidy(Choice *c)
{
	char text[160];
	int old[ALL];
	memcpy(old, c->order, sizeof(old));
	int k = 0;
	for (int i = 0; i < ALL; ++i)
		if (old[i] >= 0 && is_there(old[i])) c->order[k++] = old[i];
	while (k < ALL) c->order[k++] = -1;
	read_order(write_order(c->order, text, sizeof(text)), c->order);
}

/* ---- ViceTuner and VI.QSSR (#34): QSSR skips itself while ViceTuner runs, so while both are there only one is on. */

static int has_word(const char *text, const char *word)
{
	for (size_t n = strlen(word); *text; ++text)
		if (!strncasecmp(text, word, n)) return 1;
	return 0;
}
static int is_qssr(int m)
{
	const Added *a = m >= X0 && m < ALL ? &g.added[m - X0] : NULL;
	return a && a->slot[0] && (has_word(a->name, "qssr") || has_word(a->file, "qssr"));
}
static int pair_there(void)
{
	for (int m = X0; m < ALL && g.listed[M_TUNER] == 1; ++m)
		if (is_qssr(m)) return 1;
	return 0;
}
/* Both on: one goes off, ViceTuner unless keep_tuner.  1: something changed. */
static int one_of_two(int *on, int keep_tuner)
{
	int qssr = 0;
	for (int m = X0; m < ALL; ++m) qssr |= is_qssr(m) && on[m];
	if (!qssr || !on[M_TUNER] || !pair_there()) return 0;
	for (int m = X0; m < ALL && keep_tuner; ++m)
		if (is_qssr(m)) on[m] = 0;
	on[M_TUNER] = keep_tuner;
	return 1;
}
/* With g_lock, each time the pack learns what is there.  It saves only when both were on, so it acts once. */
static int save(void);
static void keep_qssr(void)
{
	int changed = one_of_two(g.now.on, 0);
	for (int p = 0; p < g.profiles; ++p) changed |= one_of_two(g.profile[p].c.on, 0);
	if (changed) save();
}
/* /on: only ViceTuner switched on, from the page's switch, keeps it.  A profile or anything else keeps QSSR. */
static void take_on(const char *ids)
{
	int was[ALL], only_tuner = 1;
	memcpy(was, g.now.on, sizeof(was));
	read_ids(ids, g.now.on);
	for (int m = 0; m < ALL; ++m)
		if (m != M_TUNER && m != M_DEBUG && was[m] != g.now.on[m]) only_tuner = 0;
	one_of_two(g.now.on, only_tuner && !was[M_TUNER]);
}

/* ---- settings */

/* Which of names the word is, or -1.  An unknown one is never taken, so a bad value can't break the page. */
static int which(const char *const *names, int n, const char *word, size_t len)
{
	for (int i = 0; i < n; ++i)
		if (strlen(names[i]) == len && !strncmp(word, names[i], len)) return i;
	return -1;
}

static void load(void)
{
	char line[512];
	int m, picked = 0;
	for (m = 0; m < MODS; ++m) g.now.on[m] = 1;
	read_order("", g.now.order);
	FILE *f = fopen(SETTINGS, "r");
	while (f && fgets(line, sizeof(line), f)) {
		line[strcspn(line, "\r\n")] = 0;
		char *bar;
		if (!strncmp(line, "mod=", 4)) { /* these come first */
			char *end, *file, *name;
			long i = strtol(line + 4, &end, 10);
			if (i < 0 || i >= ADDED || *end++ != '|' || !(file = strchr(end, '|')) || !(name = strchr(file + 1, '|'))) continue;
			*file++ = *name++ = 0;
			if (!*end || !*file || !*name || strlen(end) >= sizeof(g.added->slot) || strlen(file) >= sizeof(g.added->file)) continue;
			snprintf(g.added[i].slot, sizeof(g.added->slot), "%s", end);
			snprintf(g.added[i].file, sizeof(g.added->file), "%s", file);
			snprintf(g.added[i].name, sizeof(g.added->name), "%s", name);
		} else if (!strncmp(line, "mod_port=", 9)) {
			int i, port;
			if (sscanf(line + 9, "%d|%d", &i, &port) == 2 && i >= 0 && i < ADDED && port > 0 && port < 65536) g.added[i].port = port;
		} else if (!strncmp(line, "on=", 3)) read_ids(line + 3, g.now.on);
		else if (!strncmp(line, "order=", 6)) read_order(line + 6, g.now.order);
		else if (!strncmp(line, "by_itself=", 10)) g.by_itself = line[10] == '1';
		else if (!strncmp(line, "layout=", 7)) g.layout = which(LAYOUT, LAYOUTS, line + 7, strlen(line + 7)) == 1;
		else if (!strncmp(line, "theme=", 6)) {
			int t = which(THEME, THEMES, line + 6, strlen(line + 6));
			g.theme = t > 0 ? t : 0;
		}
		else if (!strncmp(line, "stop_on_close=", 14)) g.stop_on_close = line[14] == '1';
		else if (!strncmp(line, "stops_on_close=", 15)) {
			picked = 1;
			for (const char *at = line + 15; (m = next_id(&at)) != -2;)
				if (m >= X0) g.also[m - X0] = 1;
		} else if (!strncmp(line, "profile=", 8) && g.profiles < NAMES && (bar = strrchr(line, '|')) && bar > line + 8) {
			*bar = 0;
			snprintf(g.profile[g.profiles].name, NAME_LEN, "%s", line + 8);
			read_order("", g.profile[g.profiles].c.order);
			read_ids(bar + 1, g.profile[g.profiles++].c.on);
		} else if (!strncmp(line, "profile_order=", 14) && g.profiles) read_order(line + 14, g.profile[g.profiles - 1].c.order);
	}
	if (f) fclose(f);
	for (int i = 0; i < ADDED && !picked; ++i) g.also[i] = !once_per_session(g.added[i].file, g.added[i].slot); /* as Reset does */
	tidy(&g.now);
}
/* Written whole and then put in place, so that it is never half. */
static int save(void)
{
	char ids[160];
	FILE *f = fopen(SETTINGS ".new", "w");
	if (!f) return -1;
	for (int i = 0; i < ADDED; ++i)
		if (g.added[i].slot[0]) fprintf(f, "mod=%d|%s|%s|%s\n", i, g.added[i].slot, g.added[i].file, g.added[i].name);
	for (int i = 0; i < ADDED; ++i)
		if (g.added[i].slot[0] && g.added[i].port) fprintf(f, "mod_port=%d|%d\n", i, g.added[i].port);
	fprintf(f, "on=%s\n", write_ids(g.now.on, ids, sizeof(ids)));
	fprintf(f, "order=%s\nby_itself=%d\n", write_order(g.now.order, ids, sizeof(ids)), g.by_itself);
	int also[ALL] = {0};
	for (int i = 0; i < ADDED; ++i) also[X0 + i] = g.added[i].slot[0] && g.also[i];
	fprintf(f, "stop_on_close=%d\nstops_on_close=%s\n", g.stop_on_close, write_ids(also, ids, sizeof(ids)));
	fprintf(f, "layout=%s\ntheme=%s\n", LAYOUT[g.layout], THEME[g.theme]); /* 3.25.1 and older skip these lines */
	for (int i = 0; i < g.profiles; ++i) {
		fprintf(f, "profile=%s|%s\n", g.profile[i].name, write_ids(g.profile[i].c.on, ids, sizeof(ids)));
		fprintf(f, "profile_order=%s\n", write_order(g.profile[i].c.order, ids, sizeof(ids)));
	}
	int bad = ferror(f);
	return fclose(f) || bad || rename(SETTINGS ".new", SETTINGS) ? -1 : 0;
}

/* ---- added mods */

/* Payload Manager's list, for the page's thread.  The caller frees it. */
static Listed *read_list(int *n)
{
	const size_t cap = 0x80000;
	char *text = malloc(cap);
	Listed *all = calloc(LISTED, sizeof(*all));
	const char *list = text && all ? web_into(text, cap, 4, MANAGER, 0, "/list_payloads") : NULL;
	*n = list ? read_payloads(list, all, LISTED) : -1;
	free(text);
	if (*n >= 0) return all;
	free(all);
	return NULL;
}
static void name_of(const Listed *l, char out[64])
{
	const char *from = l->name[0] ? l->name : l->file;
	snprintf(out, 64, "%.63s", from);
	size_t n = strlen(out);
	if (from == l->file && n > 4 && !strcasecmp(out + n - 4, ".elf")) out[n - 4] = 0;
	for (char *c = out; *c; ++c)
		if ((unsigned char)*c < ' ' || *c == '|') *c = ' ';
}
static const char *add_mod(const char *slot)
{
	int n, i = 0, at = -1;
	const char *no = NULL;
	Listed *all = read_list(&n);
	if (!all) return "Payload Manager does not answer. Open it and try again.";
	for (int k = 0; k < n && at < 0; ++k)
		if (!strcmp(all[k].slot, slot)) at = k;
	pthread_mutex_lock(&g_lock);
	while (i < ADDED && g.added[i].slot[0]) ++i;
	for (int k = 0; k < ADDED; ++k)
		if (!strcmp(g.added[k].slot, slot) && *slot) no = "It is in the list already.";
	if (at < 0) no = "It is not in Payload Manager's list any more.";
	else if (is_ours(all[at].file) || strpbrk(all[at].slot, "|\r\n") || strpbrk(all[at].file, "|\r\n")) no = "This one can't be added.";
	else if (!no && i == ADDED) no = "There are 12 added mods already. Remove one first.";
	if (!no) {
		memcpy(g.added[i].slot, all[at].slot, sizeof(g.added->slot));
		memcpy(g.added[i].file, all[at].file, sizeof(g.added->file));
		name_of(&all[at], g.added[i].name);
		memcpy(g.added[i].path, all[at].path, sizeof(g.added->path));
		g.added[i].port = 0;
		g.also[i] = !once_per_session(g.added[i].file, g.added[i].slot);
		g.now.on[X0 + i] = 1;
		g.listed[X0 + i] = 1;
		one_of_two(g.now.on, 0);
		tidy(&g.now);
		for (int p = 0; p < g.profiles; ++p) tidy(&g.profile[p].c);
		if (save()) no = "The settings could not be saved.";
	}
	pthread_mutex_unlock(&g_lock);
	free(all);
	return no;
}
/* "x0 8097"; without a number it has no page. */
static const char *set_port(const char *text)
{
	const char *no = "There is no such mod.", *number = strchr(text, ' ');
	char id[8] = "", *end = NULL;
	const char *at = id;
	long port = number ? strtol(number + 1, &end, 10) : 0;
	if (!number || (size_t)(number - text) >= sizeof(id)) return no;
	if (*end || port < 0 || port > 65535) return "A port is a number from 1 to 65535.";
	memcpy(id, text, (size_t)(number - text));
	pthread_mutex_lock(&g_lock);
	int m = next_id(&at);
	if (m >= X0) {
		g.added[m - X0].port = (int)port;
		no = save() ? "The settings could not be saved." : NULL;
	}
	pthread_mutex_unlock(&g_lock);
	return no;
}
static const char *remove_mod(const char *id)
{
	const char *no = "There is no such mod.";
	pthread_mutex_lock(&g_lock);
	int m = next_id(&id);
	if (m >= X0 && g.phase != IDLE) no = "Stop the mods first.";
	else if (m >= X0) {
		memset(&g.added[m - X0], 0, sizeof(*g.added));
		g.also[m - X0] = 0;
		added_forget(m - X0);
		g.now.on[m] = g.ran.on[m] = g.state[m] = 0;
		tidy(&g.now);
		for (int p = 0; p < g.profiles; ++p) {
			g.profile[p].c.on[m] = 0;
			tidy(&g.profile[p].c);
		}
		no = save() ? "The settings could not be saved." : NULL;
	}
	pthread_mutex_unlock(&g_lock);
	return no;
}

/* ---- the other thread */

static int leftovers(void) { return port_open(VIMOD_LOCK) || port_open(REPLAY); }

/* With g_lock: which added ones are in the list, and where their files are. */
static void know(const Listed *all, int n)
{
	for (int i = 0; i < ADDED; ++i) {
		if (!g.added[i].slot[0]) continue;
		int at = find_listed(all, n, g.added[i].slot, g.added[i].file);
		g.listed[X0 + i] = at >= 0;
		memcpy(g.added[i].path, at >= 0 ? all[at].path : "", at >= 0 ? sizeof(g.added->path) : 1);
	}
}
static void look(void) /* which of the three are in Payload Manager's list */
{
	static const struct { int mod; const char *word; } THREE[] = {{M_LEONIDA, "leonida"}, {M_TUNER, "vicetuner"}, {M_DEBUG, "ps5debug"}};
	char slot[512], name[512];
	const char *list = web(MANAGER, 0, "/list_payloads");
	for (int i = 0; i < 3; ++i) {
		int is = !list ? -1 : pick_payload(list, THREE[i].word, slot, sizeof(slot), name, sizeof(name)) > 0;
		LOCKED(g.listed[THREE[i].mod] = is);
	}
	Listed *all = list ? malloc(sizeof(*all) * LISTED) : NULL;
	int n = all ? read_payloads(list, all, LISTED) : 0;
	pthread_mutex_lock(&g_lock);
	if (all) know(all, n);
	keep_qssr();
	pthread_mutex_unlock(&g_lock);
	free(all);
	const char *running = list ? web(MANAGER, 0, "/processes_list") : NULL; /* list is used up by now */
	if (running) LOCKED(g.tuner_runs = has_word(running, "vicetuner"));
}
static void *start_mods(void *old)
{
	int on[MODS], order[ALL + 1], extras = 0, usual;
	Extra extra[ADDED];
	if (old) pthread_join(*(pthread_t *)old, NULL);
	free(old);
	g_is_worker = 1;
	panel_may_end();
	pthread_mutex_lock(&g_lock);
	memcpy(on, g.ran.on, sizeof(on));
	memcpy(order, g.ran.order, sizeof(g.ran.order));
	order[ALL] = -1;
	usual = is_usual(&g.ran);
	for (int i = 0; i < ALL && g.ran.order[i] >= 0; ++i) {
		int m = g.ran.order[i];
		if (m >= X0 && g.ran.on[m]) {
			Extra *x = &extra[extras++];
			*x = (Extra){.mod = m, .index = m - X0};
			memcpy(x->slot, g.added[m - X0].slot, sizeof(x->slot));
			memcpy(x->file, g.added[m - X0].file, sizeof(x->file));
			memcpy(x->name, g.added[m - X0].name, sizeof(x->name));
		}
	}
	pthread_mutex_unlock(&g_lock);
	if (!usual) note("the pack's mods are not in their standard order");
	int how = run_order(on, order, extra, extras);
	pthread_mutex_lock(&g_lock);
	if (how == REFUSED || how == LEFT) {
		g.phase = how == LEFT ? LEFTOVER : IDLE;
		memset(g.state, 0, sizeof(g.state));
	} else {
		g.phase = how == CLOSED ? LEFTOVER : RUNNING;
		if (how == DONE) g.says[0] = 0;
	}
	pthread_mutex_unlock(&g_lock);
	look(); /* for the page: where the added ones are now */
	return NULL;
}
static void *stop_mods(void *old)
{
	if (old) pthread_join(*(pthread_t *)old, NULL);
	free(old);
	char ids[160], on[160];
	int now[ALL], after = g_after_game;
	Picked pick = {0, 0};
	g_end = 0;
	pthread_mutex_lock(&g_lock);
	memcpy(now, g.now.on, sizeof(now));
	for (int i = 0; i < ADDED; ++i)
		if (g.added[i].slot[0] && g.also[i]) {
			pick.added |= 1u << i;
			pick.qssr |= once_per_session(g.added[i].file, g.added[i].slot);
		}
	pthread_mutex_unlock(&g_lock);
	write_ids(now, ids, sizeof(ids));
	/* only those that the next Start can load again: one started by hand may be missing in the list */
	if (g_every) reset_on(ids, web(MANAGER, 0, "/list_payloads"), on, sizeof(on));
	else snprintf(on, sizeof(on), "%s", ids);
	if (port_open(SLIDERS_PAGE)) web(SLIDERS_PAGE, 1, "/stop");
	int bad = after ? run_reset_picked(1, g_every, on, &pick) : run_reset(1, g_every, on);
	if (after && bad && game_open()) {
		note("GTA VI was opened again while the mods were being stopped");
		panel_says("GTA VI was opened again before all the mods were stopped. When you close it, the rest stop by themselves.");
	}
	g_after_game = 0;
	if (!bad) g_before = 0;
	pthread_mutex_lock(&g_lock);
	g.phase = bad ? LEFTOVER : IDLE;
	if (!bad) memset(g.state, 0, sizeof(g.state));
	pthread_mutex_unlock(&g_lock);
	return NULL;
}
static void *look_first(void *old)
{
	(void)old;
	look();
	return NULL;
}
/* It waits for the one before it by itself, so the page goes on. */
static int work(void *(*what)(void *))
{
	pthread_t *old = NULL;
	pthread_attr_t attr;
	if (g_has_worker && (old = malloc(sizeof(*old)))) *old = g_worker;
	pthread_attr_init(&attr);
	pthread_attr_setstacksize(&attr, 0x100000);
	int bad = pthread_create(&g_worker, &attr, what, old);
	pthread_attr_destroy(&attr);
	if (bad) {
		if (old) g_worker = *old;
		free(old);
		return -1;
	}
	g_has_worker = 1;
	return 0;
}

/* So that nobody is stuck with it: the page may be behind the game by now. */
static void by_itself_is_on(void)
{
	char at[64], line[256];
	if (my_address(at, sizeof(at))) snprintf(line, sizeof(line), "The mods start by themselves. To turn that off, open port %d of this PS5's address on your computer.", PANEL_PORT);
	else snprintf(line, sizeof(line), "The mods start by themselves. To turn that off, open this on your computer:\nhttp://%s:%d", at, PANEL_PORT);
	notify(line);
}

static const char *do_start(void)
{
	const char *no = NULL;
	int any = 0, late = 0;
	pthread_mutex_lock(&g_lock);
	for (int m = 0; m < ALL; ++m) any |= g.now.on[m];
	if (g.phase != IDLE) no = "The mods are being started already, or they run.";
	else if (!any) no = "No mods are switched on.";
	else {
		g.phase = STARTING;
		g.says[0] = 0;
		g.ran = g.now;
		for (int m = 0; m < ALL; ++m) g.state[m] = g.now.on[m] ? S_NEXT : S_OFF;
		for (int i = 0, after = 0; i < ALL && g.now.order[i] >= 0; ++i) { /* is there one for after the save is loaded? */
			after |= g.now.order[i] == M_GAME;
			late |= after && g.now.on[g.now.order[i]];
		}
		g.state[M_GAME] = late || g.now.on[M_REPLAY] ? S_NEXT : S_OFF;
	}
	pthread_mutex_unlock(&g_lock);
	if (no) return no;
	g_began = time(NULL);
	unlink(LOG_PATH);
	note("GTA 6 Mod Manager " VERSION);
	if (work(start_mods)) {
		LOCKED(g.phase = IDLE);
		return "It could not be started. Try again.";
	}
	return NULL;
}
/* `anyway`: Reset, on the page or from GTA Reset.  It also clears mods away that the page knows nothing of, and ends the
 * switched-on ViceTuner and Leonida, which "Stop the mods" leaves for the next game. */
static const char *do_stop(int anyway, int after_game)
{
	int phase;
	LOCKED(phase = g.phase);
	if (phase == IDLE && !anyway) return "Nothing is running.";
	if (phase == STOPPING) return "The mods are being stopped already.";
	if (game_open()) return "GTA VI is open. Save by hand, close the game, then stop the mods.";
	LOCKED(g.phase = STOPPING; g.says[0] = 0);
	g_end = 1;
	g_every = anyway || g_before;
	g_after_game = after_game;
	if (work(stop_mods)) {
		g_after_game = 0;
		LOCKED(g.phase = LEFTOVER);
		return "It could not be done. Try again.";
	}
	return NULL;
}

/* Malice ends with the game, so the mods have to be stopped and started for the next time.  With "Stop the mods when
 * GTA VI closes" that is done here, once the game has been gone for a while: the same as Reset. */
static void watch_game(void)
{
	static const char ENDED[] = "GTA VI was closed, and Malice Menu ended with it. Stop the mods and start them again before you play.";
	static Closed seen;
	static int untold; /* Malice ended, but the game came back before the mods were stopped */
	struct timespec now;
	int phase, malice, after;
	LOCKED(phase = g.phase; malice = g.state[M_MALICE] == S_RUNS; after = g.stop_on_close);
	int busy = phase == STARTING || phase == RUNNING || phase == LEFTOVER;
	clock_gettime(CLOCK_MONOTONIC, &now);
	int was = closed_tick(&seen, busy, busy && game_open(), now.tv_sec);
	if (!busy) untold = 0;
	if (was == JUST_CLOSED && phase == RUNNING && malice) {
		if (after) untold = 1;
		else tell(ENDED);
		LOCKED(g.phase = LEFTOVER);
	}
	if (was == BACK_AGAIN && untold) {
		untold = 0;
		tell(ENDED);
	}
	if (was != GONE) return;
	untold = 0;
	if (!after) return;
	note("GTA VI is gone: stopping the mods by themselves");
	const char *no = do_stop(1, 1);
	if (no) note(no);
}

/* ---- the page */

extern const char web_page[], web_page_end[], web_a[], web_a_end[], web_b[], web_b_end[], web_c[], web_c_end[];
typedef struct { char *at; size_t n, cap; } Out;
static void put(Out *o, const char *how, ...)
{
	va_list list;
	va_start(list, how);
	int k = o->n < o->cap ? vsnprintf(o->at + o->n, o->cap - o->n, how, list) : 0;
	va_end(list);
	if (k > 0) o->n += (size_t)k;
	if (o->n >= o->cap) o->n = o->cap - 1;
}
static void put_text(Out *o, const char *text)
{
	put(o, "\"");
	for (const unsigned char *c = (const unsigned char *)text; *c; ++c)
		if (*c == '"' || *c == '\\') put(o, "\\%c", *c);
		else if (*c < ' ' || *c == '<') put(o, "\\u%04x", *c);
		else put(o, "%c", *c);
	put(o, "\"");
}
static void put_ids(Out *o, const int *on)
{
	int n = 0;
	put(o, "[");
	for (int m = 0; m < ALL; ++m)
		if (on[m]) put(o, "%s\"%s\"", n++ ? "," : "", id_of(m));
	put(o, "]");
}
static void put_choice(Out *o, const char *ran, const Choice *c)
{
	put(o, ",\"%s\":", *ran ? "ran" : "on");
	put_ids(o, c->on);
	put(o, ",\"%sorder\":[", ran);
	for (int i = 0; i < ALL && c->order[i] >= 0; ++i) put(o, "%s\"%s\"", i ? "," : "", id_of(c->order[i]));
	put(o, "]");
}
static size_t state(char *into, size_t cap)
{
	static char log[0x2000];
	Out o = {into, 0, cap};
	FILE *f = fopen(LOG_PATH, "rb");
	size_t n = 0;
	if (f) {
		if (!fseek(f, 0, SEEK_END) && ftell(f) >= (long)sizeof(log)) fseek(f, 1 - (long)sizeof(log), SEEK_END);
		else rewind(f);
		n = fread(log, 1, sizeof(log) - 1, f);
		fclose(f);
	}
	log[n] = 0;
	static char paths[ADDED][sizeof(g.added->path)];
	int gone[ADDED];
	LOCKED(for (int i = 0; i < ADDED; ++i) memcpy(paths[i], g.added[i].path, sizeof(*paths)));
	for (int i = 0; i < ADDED; ++i) gone[i] = file_gone(paths[i]);
	pthread_mutex_lock(&g_lock);
	put(&o, "{\"version\":\"" VERSION "\",\"phase\":\"%s\",\"by_itself\":%s,\"stop_on_close\":%s", PHASE[g.phase], g.by_itself ? "true" : "false", g.stop_on_close ? "true" : "false");
	put(&o, ",\"layout\":\"%s\",\"theme\":\"%s\"", LAYOUT[g.layout], THEME[g.theme]);
	put_choice(&o, "", &g.now);
	put_choice(&o, "ran_", &g.ran);
	put(&o, ",\"added\":[");
	for (int i = 0, k = 0; i < ADDED; ++i) {
		if (!g.added[i].slot[0]) continue;
		put(&o, "%s{\"id\":\"%s\",\"n\":", k++ ? "," : "", id_of(X0 + i));
		put_text(&o, g.added[i].name);
		put(&o, ",\"file\":");
		put_text(&o, g.added[i].file);
		put(&o, ",\"path\":");
		put_text(&o, g.added[i].path);
		put(&o, ",\"port\":%d,\"missing\":%s,\"stays\":%s,\"also\":%s}", g.added[i].port, gone[i] && !strcmp(paths[i], g.added[i].path) ? "true" : "false", once_per_session(g.added[i].file, g.added[i].slot) ? "true" : "false", g.also[i] ? "true" : "false");
	}
	put(&o, "]");
	put(&o, ",\"profiles\":[");
	for (int i = 0; i < g.profiles; ++i) {
		put(&o, "%s{\"n\":", i ? "," : "");
		put_text(&o, g.profile[i].name);
		put_choice(&o, "", &g.profile[i].c);
		put(&o, "}");
	}
	put(&o, "],\"qssr\":[");
	for (int m = X0, k = 0; m < ALL && pair_there(); ++m)
		if (is_qssr(m)) put(&o, "%s\"%s\"", k++ ? "," : "", id_of(m));
	put(&o, "],\"tuner_runs\":%s,\"mods\":{", g.tuner_runs ? "true" : "false");
	for (int m = 0; m < ALL; ++m)
		if (is_there(m)) put(&o, "%s\"%s\":\"%s\"", m ? "," : "", id_of(m), STATE[g.state[m]]);
	put(&o, "},\"unlisted\":[");
	for (int m = 0, k = 0; m < ALL; ++m)
		if (is_there(m) && !g.listed[m]) put(&o, "%s\"%s\"", k++ ? "," : "", id_of(m));
	put(&o, "],\"use\":\"%s\",\"before\":\"%s\",\"starter\":\"%s\",\"says\":", g_versions.use, g_versions.before, g_versions.starter);
	put_text(&o, g.says);
	pthread_mutex_unlock(&g_lock);
	put(&o, ",\"log\":");
	put_text(&o, log);
	put(&o, "}");
	return o.n;
}

/* What can be added. */
static size_t offer(char *into, size_t cap)
{
	Out o = {into, 0, cap};
	int n, k = 0;
	Listed *all = read_list(&n);
	if (!all) return 0;
	LOCKED(know(all, n)); /* a file put back shows at once */
	put(&o, "[");
	for (int i = 0; i < n && o.n + 1000 < cap; ++i) {
		char name[64];
		int known = is_ours(all[i].file);
		pthread_mutex_lock(&g_lock);
		for (int a = 0; a < ADDED; ++a) known |= !strcmp(g.added[a].slot, all[i].slot);
		pthread_mutex_unlock(&g_lock);
		if (known) continue;
		name_of(&all[i], name);
		put(&o, "%s{\"slot\":", k++ ? "," : "");
		put_text(&o, all[i].slot);
		put(&o, ",\"n\":");
		put_text(&o, name);
		put(&o, ",\"file\":");
		put_text(&o, all[i].file);
		put(&o, ",\"by\":");
		put_text(&o, all[i].author);
		put(&o, "}");
	}
	put(&o, "]");
	free(all);
	return o.n;
}

static int g_notes;
static void send_all(int s, const char *p, size_t n)
{
	while (n) {
		ssize_t k = send(s, p, n, 0);
		if (k <= 0) return;
		p += k, n -= (size_t)k;
	}
}
static void answer(int s, const char *status, const char *type, const char *body, size_t n)
{
	char head[512];
	int h = snprintf(head, sizeof(head), "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: %s\r\n"
	    "X-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\nConnection: close\r\n\r\n",
	    status, type, n, strstr(type, "font") ? "max-age=86400" : "no-store");
	send_all(s, head, (size_t)h);
	send_all(s, body, n);
}
/* 200 with nothing, or why not. */
static void said(int s, const char *no) { answer(s, no ? "409 Conflict" : "200 OK", "text/plain; charset=utf-8", no ? no : "", no ? strlen(no) : 0); }

/* The value of a header, up to its line's end; 0 when it is not there. */
static int header(const char *ask, const char *name, char *out, size_t cap)
{
	for (const char *line = strstr(ask, "\r\n"); line && line[2] && line[2] != '\r'; line = strstr(line + 2, "\r\n")) {
		size_t n = strlen(name);
		if (strncasecmp(line + 2, name, n) || line[2 + n] != ':') continue;
		const char *v = line + 3 + n;
		v += strspn(v, " \t");
		snprintf(out, cap, "%.*s", (int)strcspn(v, "\r\n"), v);
		return 1;
	}
	return 0;
}
/* Only by address: a website that points its own name at this PS5 gets nothing. */
static int host_ok(const char *ask)
{
	char host[128];
	if (!header(ask, "Host", host, sizeof(host))) return 0;
	host[strcspn(host, ":")] = 0;
	return !strcmp(host, "localhost") || (host[0] && strspn(host, "0123456789.") == strlen(host));
}

static const char *add_profile(char *body)
{
	const char *no = NULL;
	char *ids = strchr(body, '\n'), *order = ids ? strchr(ids + 1, '\n') : NULL;
	if (!ids) return "That name can't be used.";
	if (order) *order = 0;
	*ids++ = 0;
	for (char *c = body; *c; ++c)
		if ((unsigned char)*c < ' ' || *c == '|') *c = ' ';
	body += strspn(body, " ");
	if (!*body || strlen(body) >= NAME_LEN) return "That name can't be used.";
	pthread_mutex_lock(&g_lock);
	int i = 0;
	while (i < g.profiles && strcmp(g.profile[i].name, body)) ++i; /* the same name: replaced */
	if (i == NAMES) no = "There are 8 profiles already. Delete one first.";
	else {
		snprintf(g.profile[i].name, NAME_LEN, "%s", body);
		read_ids(ids, g.profile[i].c.on);
		one_of_two(g.profile[i].c.on, 0);
		read_order(order ? order + 1 : "", g.profile[i].c.order);
		if (i == g.profiles) ++g.profiles;
		if (save()) no = "The settings could not be saved.";
	}
	pthread_mutex_unlock(&g_lock);
	return no;
}
static const char *drop_profile(const char *name)
{
	const char *no = "There is no such profile.";
	pthread_mutex_lock(&g_lock);
	for (int i = 0; i < g.profiles; ++i)
		if (!strcmp(g.profile[i].name, name)) {
			memmove(g.profile + i, g.profile + i + 1, sizeof(Profile) * (size_t)(g.profiles - i - 1));
			--g.profiles;
			no = save() ? "The settings could not be saved." : NULL;
			break;
		}
	pthread_mutex_unlock(&g_lock);
	return no;
}

/* "x0 1": the added mod is ended when GTA VI closes; "x0 0": it is left running then. */
static const char *also_stop(const char *text)
{
	const char *no = "There is no such mod.", *space = strchr(text, ' ');
	char id[8] = "";
	const char *at = id;
	if (!space || (size_t)(space - text) >= sizeof(id)) return no;
	memcpy(id, text, (size_t)(space - text));
	pthread_mutex_lock(&g_lock);
	int m = next_id(&at);
	if (m >= X0) {
		g.also[m - X0] = space[1] == '1';
		no = save() ? "The settings could not be saved." : NULL;
	}
	pthread_mutex_unlock(&g_lock);
	return no;
}

/* A new version, sent by the page.  All else waits meanwhile. */
static const char *take_file(int s, const char *ask, const char *body, size_t have, size_t need)
{
	char sum[80] = "";
	struct timeval limit = {10, 0};
	header(ask, "X-SHA256", sum, sizeof(sum));
	if (!need || need > PACK_MOST) return "This is not a file of GTA 6 Mod Manager.";
	char *file = have <= need ? malloc(need) : NULL;
	if (!file) return "The PS5 has no memory free for it. Try again.";
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
	memcpy(file, body, have);
	while (have < need) {
		ssize_t k = recv(s, file + have, need - have, 0);
		if (k <= 0) break;
		have += (size_t)k;
	}
	const char *no = have < need ? "The file did not arrive whole. Nothing was changed. Try again." : update_install(file, need, sum);
	free(file);
	return no;
}

/* 1: this program ends, for a newer one. */
static int serve(int s, int from_here)
{
	static char ask[0x2000], out[0x18000];
	char value[32];
	size_t have = 0, need = 0;
	char *body = NULL;
	while (have + 1 < sizeof(ask)) {
		ssize_t k = recv(s, ask + have, sizeof(ask) - 1 - have, 0);
		if (k <= 0) return 0;
		have += (size_t)k;
		ask[have] = 0;
		if (!body && (body = strstr(ask, "\r\n\r\n"))) {
			body[2] = 0; /* the headers end here */
			body += 4;
			if (header(ask, "Content-Length", value, sizeof(value))) need = strtoul(value, NULL, 10);
			if (!strncmp(ask, "POST /install ", 14) && host_ok(ask) && header(ask, "X-GTA-Mod-Pack", value, sizeof(value))) {
				said(s, take_file(s, ask, body, have - (size_t)(body - ask), need));
				return 0;
			}
			if (need >= sizeof(ask) - (size_t)(body - ask)) return 0;
		}
		if (body && have - (size_t)(body - ask) >= need) break;
	}
	if (!body || strlen(body) != need) return 0;
	char how[8] = "", path[64] = "";
	if (sscanf(ask, "%7s %63s", how, path) != 2) return 0;
	if (!host_ok(ask)) {
		answer(s, "403 Forbidden", "text/plain", "", 0);
		return 0;
	}
	if (!strcmp(how, "GET")) {
		if (!strcmp(path, "/")) answer(s, "200 OK", "text/html; charset=utf-8", web_page, (size_t)(web_page_end - web_page));
		else if (!strncmp(path, "/state", 6)) answer(s, "200 OK", "application/json", out, state(out, sizeof(out)));
		else if (!strncmp(path, "/list", 5)) {
			size_t n = offer(out, sizeof(out));
			if (n) answer(s, "200 OK", "application/json", out, n);
			else said(s, "Payload Manager does not answer. Open it and try again.");
		} else if (!strcmp(path, "/a.woff2")) answer(s, "200 OK", "font/woff2", web_a, (size_t)(web_a_end - web_a));
		else if (!strcmp(path, "/b.woff2")) answer(s, "200 OK", "font/woff2", web_b, (size_t)(web_b_end - web_b));
		else if (!strcmp(path, "/c.woff2")) answer(s, "200 OK", "font/woff2", web_c, (size_t)(web_c_end - web_c));
		else answer(s, "404 Not Found", "text/plain", "", 0);
		return 0;
	}
	/* another website can't send this header from its page */
	if (strcmp(how, "POST") || !header(ask, "X-GTA-Mod-Pack", value, sizeof(value))) {
		answer(s, "403 Forbidden", "text/plain", "", 0);
		return 0;
	}
	int bad = 0;
	if (!strcmp(path, "/note")) { /* the page's own report, for the log */
		char line[400];
		snprintf(line, sizeof(line), "page%s: %.360s", from_here ? " on the PS5" : "", body);
		for (char *c = line; *c; ++c)
			if ((unsigned char)*c < ' ') *c = ' ';
		if (++g_notes < 60) note(line);
		said(s, NULL);
	} else if (!strcmp(path, "/on")) {
		char *order = strchr(body, '\n');
		if (order) *order++ = 0;
		LOCKED(take_on(body); if (order) read_order(order, g.now.order); bad = save());
		said(s, bad ? "The settings could not be saved." : NULL);
	} else if (!strcmp(path, "/by-itself")) {
		int now = body[0] == '1', before;
		LOCKED(before = g.by_itself; g.by_itself = now; bad = save());
		if (now && !before && !bad) by_itself_is_on();
		said(s, bad ? "The settings could not be saved." : NULL);
	} else if (!strcmp(path, "/stop-on-close")) {
		LOCKED(g.stop_on_close = body[0] == '1'; bad = save());
		said(s, bad ? "The settings could not be saved." : NULL);
	} else if (!strcmp(path, "/also-stop")) said(s, also_stop(body));
	else if (!strcmp(path, "/look")) { /* "launcher teal": the home layout and the theme */
		const char *space = strchr(body, ' ');
		int layout = space ? which(LAYOUT, LAYOUTS, body, (size_t)(space - body)) : -1;
		int theme = space ? which(THEME, THEMES, space + 1, strlen(space + 1)) : -1;
		if (layout >= 0 && theme >= 0) LOCKED(g.layout = layout; g.theme = theme; bad = save());
		said(s, layout < 0 || theme < 0 ? "That look is not known." : bad ? "The settings could not be saved." : NULL);
	} else if (!strcmp(path, "/profile")) said(s, add_profile(body));
	else if (!strcmp(path, "/drop")) said(s, drop_profile(body));
	else if (!strcmp(path, "/add")) said(s, add_mod(body));
	else if (!strcmp(path, "/port")) said(s, set_port(body));
	else if (!strcmp(path, "/remove")) said(s, remove_mod(body));
	else if (!strcmp(path, "/start")) said(s, do_start());
	else if (!strcmp(path, "/stop")) said(s, do_stop(0, 0));
	else if (!strcmp(path, "/reset")) said(s, do_stop(1, 0));
	else if (!strcmp(path, "/back")) said(s, update_back());
	else if (!strcmp(path, "/switch")) {
		int idle;
		LOCKED(idle = g.phase == IDLE);
		said(s, idle ? update_switch() : "Stop the mods first.");
	} else if (!strcmp(path, "/quit")) {
		int idle;
		LOCKED(idle = g.phase == IDLE);
		said(s, from_here && idle ? NULL : "not now");
		return from_here && idle;
	} else answer(s, "404 Not Found", "text/plain", "", 0);
	return 0;
}

static int listen_here(void)
{
	struct sockaddr_in sa = {0};
	int one = 1, s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0) return -1;
	sa.sin_family = AF_INET;
	sa.sin_port = htons(PANEL_PORT);
	sa.sin_addr.s_addr = htonl(INADDR_ANY);
	setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
	if (!bind(s, (struct sockaddr *)&sa, sizeof(sa)) && !listen(s, 16)) return s;
	close(s);
	return -1;
}

int panel_run(void)
{
	for (int m = 0; m < ALL; ++m) g.listed[m] = -1;
	load();
	int door = listen_here(), left = leftovers();
	update_ready();
	if (left) {
		g.phase = LEFTOVER;
		g_before = 1;
		panel_says("Mods are still running from before. Stop them first: that closes all of them, as Reset does.");
	} else work(look_first);
	if (door < 0) { /* without the page it works as it did before there was one */
		tell("The page could not be opened. Starting the mods with your last choices.");
		const char *no = do_start();
		if (no) tell(no);
		if (g_has_worker) pthread_join(g_worker, NULL);
		return no != NULL;
	}
	if (!left && g.by_itself && !update_quiet() && !do_start()) by_itself_is_on();
	open_page();
	for (time_t last = 0;;) {
		struct timeval second = {1, 0}, limit = {1, 0};
		fd_set set;
		FD_ZERO(&set);
		FD_SET(door, &set);
		if (select(door + 1, &set, NULL, NULL, &second) > 0) {
			struct sockaddr_in who = {0};
			socklen_t size = sizeof(who);
			int s = accept(door, (struct sockaddr *)&who, &size), end = 0;
			if (s >= 0) {
				setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
				setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit));
				end = serve(s, who.sin_addr.s_addr == htonl(INADDR_LOOPBACK));
				close(s);
			}
			if (end) break;
		}
		if (time(NULL) - last >= 3) {
			last = time(NULL);
			watch_game();
			update_tick();
		}
	}
	close(door);
	return 0;
}
