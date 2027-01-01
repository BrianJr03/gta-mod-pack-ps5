/* order.c with made-up answers: what is started, in which order, and what stops it before anything was. */
#include "../src/order.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static char g_did[4096], g_said[8192];
static int g_old_sliders, g_time, g_vimod, g_replay, g_debug, g_game, g_world_at, g_end_at, g_fail, g_refuse, g_malice_at, g_malice_from, g_close_at;
static const char *g_list, *g_config, *g_procs, *g_bad_path;
static void did(const char *s) { strcat(strcat(g_did, s), " "); }
void nap(int s) { g_time += s; assert(g_time < 1000000); }
void note(const char *t) { strcat(strcat(g_said, t), "|"); }
void tell(const char *t) { note(t); }
static int g_opens; /* the game, by the person */
int game_open(void) { return g_game || (g_opens && g_time >= g_opens && !g_close_at) || (g_malice_from && !(g_close_at && g_time >= g_close_at)); }
static int g_no_debug, g_malice_bad, g_malice_goes, g_malice_begins; /* begins: the save is loaded at this time */
int malice_state(void) { assert(g_malice_from); if (g_malice_bad) return MALICE_FAILED; if (g_malice_begins > g_malice_from + 120) return MALICE_AGAIN; return g_time >= g_malice_from + g_malice_at ? MALICE_READY : MALICE_WAITS; }
static int g_short_from, g_short_at, g_slid_at;
int shortcuts_settled(void) { return g_time >= g_short_from + g_short_at; }
int data_mode_on(void) { did("datos"); return 0; }
int port_open(int p) { return p == VIMOD_LOCK ? g_vimod : p == REPLAY ? g_replay : p == SLIDERS_PAGE ? g_old_sliders : g_debug; }
int start_elf(int w) { did(w == ELF_VIMOD ? "vimod" : w == ELF_REPLAY ? "replay" : w == ELF_MALICE ? "malice" : w == ELF_SHORTCUTS ? "shortcuts" : "sliders"); if (w == g_fail) return -1; if (w == ELF_SHORTCUTS) g_short_from = g_time; if (w == ELF_SLIDERS) g_slid_at = g_time; if (w == ELF_REPLAY) g_replay = 1; if (w == ELF_MALICE) g_malice_from = g_time, ++g_malice_goes; return 0; }
const char *web(int port, int post, const char *path)
{
	if (port == SLIDERS_PAGE) { assert(post && !strcmp(path, "/stop")); did("stop-sliders"); return ""; }
	if (port == REPLAY) {
		assert(!post && !strcmp(path, "/state"));
		if (!g_replay || (g_end_at && g_time >= g_end_at)) return NULL;
		if (g_refuse) return "{\"world\":false,\"text\":\"Stopped: another mod\"}";
		return g_time >= g_world_at ? "{\"world\":true,\"text\":\"\"}" : "{\"world\":false,\"text\":\"waiting \\\"here\\\"\"}";
	}
	assert(port == MANAGER);
	if (post) { did(path); if (g_bad_path && strstr(path, g_bad_path)) return NULL; if (strstr(path, "debug")) g_debug = !g_no_debug; return "{}"; }
	return !strcmp(path, "/get_config") ? g_config : !strcmp(path, "/list_payloads") ? g_list : g_procs;
}
#define LIST "{\"items\": [ {\"slot\":\"repo/openleonida@9\",\"filename\":\"OpenLeonidaMenu.elf\"},{\"slot\":\"local/-leonida\",\"filename\":\"-leonida.elf\"}," \
	"{ \"slot\": \"repo/leo nida@1\", \"meta\":{\"a\":[1,2]}, \"filename\": \"Leonida-3.9.0.elf\"},{\"slot\":\"repo/leonida@2\",\"filename\":\"leonida-3.10.0.elf\"},{\"slot\":\"repo/ps5debug@3\",\"filename\":\"ps5debug-NG.elf\"}]}"
static int g_on[MODS], g_is[MODS + 9], g_runs; static Extra g_x[4]; static int g_xs, g_order[20];
static const int USUAL[] = {M_TUNER, M_LEONIDA, M_VIMOD, M_REPLAY, M_GAME, M_DEBUG, M_MALICE, M_SHORTCUTS, M_SLIDERS, -1};
static void put(int mod, int after) { int out[20], n = 0; if (after < 0) out[n++] = mod; for (int i = 0; g_order[i] >= 0; ++i) { out[n++] = g_order[i]; if (g_order[i] == after) out[n++] = mod; } out[n] = -1; memcpy(g_order, out, sizeof(out)); }

void added_before(void) {}
void added_after(int i) { char t[16]; snprintf(t, 16, "saw%d", i); did(t); }
int added_runs(int i) { return g_runs == i + 1; }
void mod_is(int m, int s) { g_is[m] = s; }
static int go(void) { memset(g_is, 0, sizeof(g_is)); g_did[0] = g_said[0] = 0; g_time = 0; return run_order(g_on, g_order, g_x, g_xs); }
static void only(const char *ids) { static const char *const N[] = {"replay", "sliders", "shortcuts", "vimod", "malice", "leonida", "tuner"}; for (int m = 0; m < M_DEBUG; ++m) g_on[m] = strstr(ids, N[m]) != NULL; g_on[M_DEBUG] = g_on[M_MALICE]; }
static void fresh(void) { memcpy(g_order, USUAL, sizeof(USUAL)); for (int m = 0; m < MODS; ++m) g_on[m] = 1; g_old_sliders = 0; g_bad_path = NULL; g_vimod = g_replay = g_debug = g_game = g_end_at = g_refuse = g_malice_from = g_close_at = g_malice_bad = g_malice_goes = g_malice_begins = g_no_debug = g_opens = 0; g_malice_at = 90; g_short_at = 60; g_fail = -1; g_world_at = 5000; g_list = LIST; g_config = "{\"AUTOLOAD_ENABLED\":false,\"AUTOLOAD_LIST\":\"malice.elf\"}"; g_procs = "{\"processes\":[]}"; }
#define ALL "datos /loadpayload:repo/leonida%402 vimod replay /loadpayload:repo/ps5debug%403 malice shortcuts sliders "
static void stops(const char *with, const char *started) { assert(go() > 0); assert(strstr(g_said, with)); assert(!strcmp(g_did, started)); }
int main(void)
{
	char slot[64], name[64];
	assert(pick_payload("{\"items\":[{\"slot\":\"a\\/b\",\"filename\":\"x\\u002dleonida.elf\"}]}", "leonida", slot, 64, name, 64) == 1 && !strcmp(slot, "a/b") && !strcmp(name, "x-leonida.elf"));
	assert(!pick_payload("{\"items\":[{\"slot\":\"a", "leonida", slot, 64, name, 64) && !pick_payload("", "leonida", slot, 64, name, 64));
	fresh(); assert(!go() && !strcmp(g_did, ALL) && g_time >= 5010);
	fresh(); g_config = "{\"AUTOLOAD_ENABLED\":true,\"AUTOLOAD_LIST\":\"leonida.elf, GTA Mod Pack.elf, GTA Sliders.elf\"}"; assert(!go() && !strcmp(g_did, ALL));
	fresh(); g_procs = "{\"processes\":[{\"pid\":1,\"name\":\"Leonida.elf\"}]}"; g_debug = 1; assert(!go() && !strcmp(g_did, "datos vimod replay malice shortcuts sliders "));
	fresh(); g_config = "{\"AUTOLOAD_ENABLED\": true, \"AUTOLOAD_LIST\": \"a.elf, Malice.elf\"}"; stops("take Malice.elf out", "");
	fresh(); g_config = NULL; stops("does not answer", "");
	fresh(); g_list = NULL; stops("could not be read", "");
	fresh(); g_list = "{\"items\":[{\"slot\":\"x\",\"filename\":\"ps5debug.elf\"}]}"; stops("Leonida is not in", "");
	fresh(); g_list = "{\"items\":[{\"slot\":\"x\",\"filename\":\"leonida.elf\"}]}"; stops("ps5debug-NG is not in", "");
	fresh(); g_vimod = 1; stops("running already", "");
	fresh(); g_game = 1; stops("GTA VI is open", "");
	fresh(); g_config = "{\"AUTOLOAD_ENABLED\":true,\"AUTOLOAD_LIST\":\"GTA Shortcuts.elf\"}"; stops("take GTA Shortcuts.elf out", "");
	fresh(); g_procs = "{\"processes\":[{\"pid\":1,\"name\":\"mod-shortcuts.elf\"}]}"; stops("Shortcuts is running already", "");
	/* ViceTuner: before Leonida, only when it is in the list and does not run yet */
#define TUNER "{\"items\":[{\"slot\":\"repo/vt@2.4.4\",\"filename\":\"ViceTuner_v2.4.4.elf\"},{\"slot\":\"repo/vt@2.4.10\",\"filename\":\"ViceTuner_v2.4.10.elf\"},{\"slot\":\"L\",\"filename\":\"leonida.elf\"},{\"slot\":\"debug\",\"filename\":\"ps5debug.elf\"}]}"
#define REST "vimod replay /loadpayload:debug malice shortcuts sliders "
	fresh(); g_list = TUNER; assert(!go() && !strcmp(g_did, "datos /loadpayload:repo/vt%402.4.10 /loadpayload:L " REST));
	fresh(); g_list = TUNER; g_procs = "{\"processes\":[{\"pid\":1,\"name\":\"ViceTuner.elf\"},{\"pid\":2,\"name\":\"leonida-ee.elf\"}]}"; assert(!go() && !strcmp(g_did, "datos " REST));
	fresh(); g_list = TUNER; g_procs = "{\"processes\":[{\"pid\":2,\"name\":\"leonida-ee.elf\"}]}"; assert(!go() && !strcmp(g_did, "datos /loadpayload:repo/vt%402.4.10 " REST));
	fresh(); g_list = TUNER; g_bad_path = "vt%40"; stops("Not loaded this time: ViceTuner.", "datos /loadpayload:repo/vt%402.4.10 /loadpayload:L " REST); assert(!strstr(g_said, "Stopped"));
	fresh(); g_bad_path = "leonida"; stops("Stopped: Payload Manager could not start leonida", "datos /loadpayload:repo/leonida%402 ");
	/* one that fails never holds back the next */
	fresh(); g_fail = ELF_VIMOD; stops("Not loaded this time: VIModLoader.", ALL);
	fresh(); g_end_at = 1; g_game = 0; g_opens = 100; stops("Not loaded this time: GTA Replay.", ALL); assert(g_time >= 160);
	fresh(); g_end_at = 300; g_opens = 100; stops("Not loaded this time: GTA Replay.", ALL);
	fresh(); g_fail = ELF_REPLAY; g_opens = 100; stops("Not loaded this time: GTA Replay.", ALL);
	fresh(); g_refuse = 1; stops("Not loaded this time: GTA Replay.", ALL);
	fresh(); g_malice_bad = 1; stops("Not loaded this time: Malice.", ALL);
	fresh(); g_malice_at = 10000; stops("Not loaded this time: Malice.", ALL);
	fresh(); g_refuse = g_malice_bad = 1; stops("Not loaded this time: GTA Replay, Malice.", ALL);
	fresh(); g_no_debug = 1; stops("Not loaded this time: Malice.", "datos /loadpayload:repo/leonida%402 vimod replay /loadpayload:repo/ps5debug%403 shortcuts sliders ");
	fresh(); g_fail = ELF_SHORTCUTS; stops("Not loaded this time: GTA Shortcuts.", ALL);
	fresh(); g_end_at = 1; g_opens = 100; g_malice_begins = 600; assert(go() == 1 && strstr(g_said, "time: GTA Replay.") && g_malice_goes == 4 && strstr(g_did, "malice malice malice malice shortcuts sliders "));
	fresh(); g_close_at = 5050; stops("GTA VI closed", "datos /loadpayload:repo/leonida%402 vimod replay /loadpayload:repo/ps5debug%403 malice ");
	/* GTA Sliders: after "Ready", but not held back for ever, nor by a mod that failed; one that runs already doesn't matter */
	fresh(); assert(!go() && g_slid_at >= g_short_from + 60 && g_slid_at < g_short_from + 70);
	fresh(); g_short_at = 100000; assert(!go() && g_slid_at <= g_short_from + 200);
	fresh(); g_fail = ELF_SLIDERS; stops("Not loaded this time: GTA Sliders.", ALL);
	fresh(); g_procs = "{\"processes\":[{\"pid\":1,\"name\":\"gta-sliders.elf\"},{\"pid\":2,\"name\":\"leonida-ee.elf\"}]}"; g_debug = 1; assert(!go() && !strcmp(g_did, "datos vimod replay malice shortcuts sliders "));
	/* what the page shows, and what the answer means */
	fresh(); assert(go() == DONE); for (int m = 0; m <= MODS; ++m) assert(g_is[m] == (m == M_TUNER ? S_OFF : S_RUNS));
	fresh(); g_malice_bad = 1; assert(go() == PART && g_is[M_MALICE] == S_FAILED && g_is[M_SLIDERS] == S_RUNS);
	fresh(); g_game = 1; assert(go() == REFUSED);
	fresh(); g_vimod = 1; assert(go() == LEFT);
	fresh(); g_close_at = 5050; assert(go() == CLOSED && g_is[M_MALICE] == S_FAILED);
	/* some switched off */
	fresh(); only("replay sliders shortcuts"); assert(go() == DONE && !strcmp(g_did, "replay shortcuts sliders ") && g_is[M_MALICE] == S_OFF && g_is[M_DEBUG] == S_OFF);
	fresh(); only("replay sliders"); g_list = "{\"items\":[]}"; assert(go() == DONE && !strcmp(g_did, "replay sliders "));
	fresh(); only("malice"); g_opens = 100; assert(go() == DONE && !strcmp(g_did, "/loadpayload:repo/ps5debug%403 malice ") && g_malice_from >= 160);
	fresh(); only("malice"); g_opens = 100; g_malice_begins = 600; assert(go() == DONE || g_malice_goes == 4);
	fresh(); only("shortcuts"); g_opens = 100; assert(go() == DONE && !strcmp(g_did, "shortcuts ") && g_time >= 160);
	fresh(); only("sliders"); g_opens = 100; assert(go() == DONE && !strcmp(g_did, "sliders "));
	fresh(); only("leonida"); assert(go() == DONE && !strcmp(g_did, "/loadpayload:repo/leonida%402 ") && g_time < 60 && g_is[M_GAME] == S_OFF); /* nothing to wait for */
	fresh(); only("vimod"); assert(go() == DONE && !strcmp(g_did, "datos vimod "));
	fresh(); only("vimod replay sliders shortcuts malice"); assert(go() == DONE && !strcmp(g_did, "datos vimod replay /loadpayload:repo/ps5debug%403 malice shortcuts sliders "));
	/* switched off, but there since before */
	fresh(); only("replay"); g_old_sliders = 1; g_procs = "{\"processes\":[{\"pid\":1,\"name\":\"ViceTuner.elf\"},{\"pid\":2,\"name\":\"leonida-ee.elf\"}]}";
	assert(go() == DONE && !strcmp(g_did, "stop-sliders replay ") && g_is[M_LEONIDA] == S_STAYS && g_is[M_TUNER] == S_STAYS);
	/* added ones: at their places, and never in the way of the rest */
#define MORE ",{\"slot\":\"local/a\",\"filename\":\"A Mod_v1.9.elf\"},{\"slot\":\"local/b\",\"filename\":\"b.elf\",\"name\":\"Bee\",\"author\":\"C\"},{\"slot\":\"local/a2\",\"filename\":\"a mod_v1.10.elf\"}]}"
	static char list[2048]; snprintf(list, sizeof(list), "%.*s%s", (int)strlen(LIST) - 2, LIST, MORE);
	Listed all[16]; int n = read_payloads(list, all, 16);
	assert(n == 8 && !strcmp(all[6].name, "Bee") && !strcmp(all[6].author, "C") && !all[7].name[0]);
	assert(find_listed(all, n, "local/a", "zzz") == 5 && find_listed(all, n, "gone", "A MOD-2.elf") == 7 && find_listed(all, n, "gone", "A.elf") == -1 && read_payloads("{\"items\":[{\"slot\":\"a", all, 16) == 0 && read_payloads(list, all, 2) == 2);
	assert(is_ours("GTA Mod Pack.elf") && is_ours("GTA6 MM.elf") && is_ours("GTA 6 Mod Manager.elf") && is_ours("Leonida-3.elf") && !is_ours("fps.elf") && !is_ours("mm.elf"));
	static const int AT[] = {-1, M_TUNER, M_LEONIDA, M_VIMOD, M_REPLAY, M_GAME, M_MALICE, M_SHORTCUTS, M_SLIDERS};
	static const char *const BEFORE[] = {"datos ", "datos ", "leonida%402 ", "vimod ", "replay ", "replay ", "malice ", "shortcuts ", "sliders "};
	for (int k = 0; k < 9; ++k) {
		fresh(); g_list = list; g_xs = 1; g_x[0] = (Extra){M_GAME + 1, 0, "local/b", "b.elf", "Bee"}; put(M_GAME + 1, AT[k]);
		assert(go() == DONE && g_is[M_GAME + 1] == S_RUNS); const char *at = strstr(g_did, "/loadpayload:local/b saw0 "); size_t w = strlen(BEFORE[k]);
		assert(at && at - g_did >= (long)w && !strncmp(at - w, BEFORE[k], w) && strlen(g_did) == strlen(ALL) + 26);
		fresh(); put(M_GAME + 1, AT[k]); only(""); g_list = list; g_opens = 100; assert(go() == DONE && !strcmp(g_did, "/loadpayload:local/b saw0 ") && (g_time >= 160) == (k >= 5));
	}
	fresh(); g_list = list; g_xs = 3; g_x[1] = (Extra){M_GAME + 2, 1, "gone", "none.elf", "Nun"}; g_x[2] = (Extra){M_GAME + 3, 2, "local/a", "x", "A"}; put(M_GAME + 1, -1); put(M_GAME + 3, M_SLIDERS); put(M_GAME + 2, M_SLIDERS); g_runs = 1;
	stops("Not loaded this time: Nun.", ALL "/loadpayload:local/a saw2 "); assert(g_is[M_GAME + 1] == S_RUNS && g_is[M_GAME + 2] == S_FAILED && g_is[M_GAME + 3] == S_RUNS);
	g_runs = 0; fresh(); put(M_GAME + 1, -1); put(M_GAME + 3, M_SLIDERS); put(M_GAME + 2, M_SLIDERS); g_list = list; g_bad_path = "local"; assert(go() == PART && strstr(g_said, "time: Bee, Nun, A."));
	/* an added one whose file is gone: left out, and the rest start.  A path that json_string() can't keep is not known. */
	static char gone[2048]; snprintf(gone, sizeof(gone), "%.*s,{\"slot\":\"local/g\",\"path\":\"/nonexistent/gta-test/g.elf\",\"filename\":\"g.elf\"},{\"slot\":\"local/q\",\"path\":\"/x/caf\\u00e9.elf\",\"filename\":\"q.elf\"}]}", (int)strlen(LIST) - 2, LIST);
	n = read_payloads(gone, all, 16); assert(n == 7 && !strcmp(all[5].path, "/nonexistent/gta-test/g.elf") && !all[6].path[0] && !all[0].path[0]);
	assert(file_gone(all[5].path) && !file_gone("") && !file_gone("/") && !file_gone(NULL) && !file_gone("relative.elf"));
	fresh(); g_list = gone; g_xs = 1; g_x[0] = (Extra){M_GAME + 1, 0, "local/g", "g.elf", "Gee"}; put(M_GAME + 1, M_SLIDERS);
	stops("Not loaded this time: Gee.", ALL); assert(g_is[M_GAME + 1] == S_FAILED && strstr(g_said, "its file is gone from /nonexistent/gta-test/g.elf"));
	/* the pack's own in another order */
#define ORDER(...) do { static const int o[] = {__VA_ARGS__, -1}; fresh(); g_xs = 0; memcpy(g_order, o, sizeof(o)); } while (0)
#define L "/loadpayload:repo/leonida%402 "
#define DBG "/loadpayload:repo/ps5debug%403 "
	ORDER(M_VIMOD, M_REPLAY, M_LEONIDA, M_TUNER, M_GAME, M_SLIDERS, M_SHORTCUTS, M_DEBUG, M_MALICE); g_opens = 100; assert(go() == DONE && !strcmp(g_did, "datos vimod replay " L "sliders shortcuts " DBG "malice ") && g_malice_from >= g_short_from + 60); for (int m = 0; m <= MODS; ++m) assert(g_is[m] == (m == M_TUNER ? S_OFF : S_RUNS));
	ORDER(M_VIMOD, M_REPLAY, M_LEONIDA, M_TUNER, M_GAME, M_SLIDERS, M_SHORTCUTS, M_DEBUG, M_MALICE); g_bad_path = "leonida"; stops("Not loaded this time: Leonida.", "datos vimod replay " L "sliders shortcuts " DBG "malice ");
	ORDER(M_LEONIDA, M_TUNER, M_VIMOD, M_GAME, M_REPLAY, M_DEBUG, M_MALICE, M_SHORTCUTS, M_SLIDERS); g_opens = 100; g_world_at = 0; assert(go() == DONE && !strcmp(g_did, "datos " L "vimod replay " DBG "malice shortcuts sliders ") && g_malice_from >= 160 && g_is[M_REPLAY] == S_RUNS);
	ORDER(M_SHORTCUTS, M_SLIDERS, M_TUNER, M_LEONIDA, M_REPLAY, M_GAME, M_DEBUG, M_MALICE, M_VIMOD); assert(go() == DONE && !strcmp(g_did, "datos shortcuts sliders " L "replay " DBG "malice vimod "));
	ORDER(M_SLIDERS, M_TUNER, M_LEONIDA, M_VIMOD, M_REPLAY, M_GAME, M_DEBUG, M_MALICE, M_SHORTCUTS); only("sliders"); assert(go() == DONE && !strcmp(g_did, "sliders ") && g_time < 60);
	puts("order: all ok");
}
