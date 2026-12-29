/* order.c with made-up answers: what is started, in which order, and what stops it before anything was. */
#include "../src/order.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static char g_did[4096], g_said[8192];
static int g_time, g_vimod, g_replay, g_debug, g_game, g_world_at, g_end_at, g_fail, g_refuse, g_malice_at, g_malice_from, g_close_at;
static const char *g_list, *g_config, *g_procs;
static void did(const char *s) { strcat(strcat(g_did, s), " "); }
void nap(int s) { g_time += s; assert(g_time < 1000000); }
void note(const char *t) { strcat(strcat(g_said, t), "|"); }
void tell(const char *t) { note(t); }
static int g_opens; /* the game, by the person */
int game_open(void) { return g_game || (g_opens && g_time >= g_opens && !g_close_at) || (g_malice_from && !(g_close_at && g_time >= g_close_at)); }
static int g_no_debug, g_malice_bad, g_malice_goes, g_malice_begins; /* begins: the save is loaded at this time */
int malice_state(void) { assert(g_malice_from); if (g_malice_bad) return MALICE_FAILED; if (g_malice_begins > g_malice_from + 120) return MALICE_AGAIN; return g_time >= g_malice_from + g_malice_at ? MALICE_READY : MALICE_WAITS; }
int data_mode_on(void) { did("datos"); return 0; }
int port_open(int p) { return p == VIMOD_LOCK ? g_vimod : p == REPLAY ? g_replay : g_debug; }
int start_elf(int w) { did(w == ELF_VIMOD ? "vimod" : w == ELF_REPLAY ? "replay" : w == ELF_MALICE ? "malice" : "shortcuts"); if (w == g_fail) return -1; if (w == ELF_REPLAY) g_replay = 1; if (w == ELF_MALICE) g_malice_from = g_time, ++g_malice_goes; return 0; }
const char *web(int port, int post, const char *path)
{
	if (port == REPLAY) {
		assert(!post && !strcmp(path, "/state"));
		if (!g_replay || (g_end_at && g_time >= g_end_at)) return NULL;
		if (g_refuse) return "{\"world\":false,\"text\":\"Stopped: another mod\"}";
		return g_time >= g_world_at ? "{\"world\":true,\"text\":\"\"}" : "{\"world\":false,\"text\":\"waiting \\\"here\\\"\"}";
	}
	assert(port == MANAGER);
	if (post) { did(path); if (strstr(path, "debug")) g_debug = !g_no_debug; return "{}"; }
	return !strcmp(path, "/get_config") ? g_config : !strcmp(path, "/list_payloads") ? g_list : g_procs;
}
#define LIST "{\"items\": [ {\"slot\":\"repo/openleonida@9\",\"filename\":\"OpenLeonidaMenu.elf\"},{\"slot\":\"local/-leonida\",\"filename\":\"-leonida.elf\"}," \
	"{ \"slot\": \"repo/leo nida@1\", \"meta\":{\"a\":[1,2]}, \"filename\": \"Leonida-3.9.0.elf\"},{\"slot\":\"repo/leonida@2\",\"filename\":\"leonida-3.10.0.elf\"},{\"slot\":\"repo/ps5debug@3\",\"filename\":\"ps5debug-NG.elf\"}]}"
static int go(void) { g_did[0] = g_said[0] = 0; g_time = 0; return run_order(); }
static void fresh(void) { g_vimod = g_replay = g_debug = g_game = g_end_at = g_refuse = g_malice_from = g_close_at = g_malice_bad = g_malice_goes = g_malice_begins = g_no_debug = g_opens = 0; g_malice_at = 90; g_fail = -1; g_world_at = 5000; g_list = LIST; g_config = "{\"AUTOLOAD_ENABLED\":false,\"AUTOLOAD_LIST\":\"malice.elf\"}"; g_procs = "{\"processes\":[]}"; }
#define ALL "datos /loadpayload:repo/leonida%402 vimod replay /loadpayload:repo/ps5debug%403 malice shortcuts "
static void stops(const char *with, const char *started) { assert(go() == 1); assert(strstr(g_said, with)); assert(!strcmp(g_did, started)); }
int main(void)
{
	char slot[64], name[64];
	assert(pick_payload("{\"items\":[{\"slot\":\"a\\/b\",\"filename\":\"x\\u002dleonida.elf\"}]}", "leonida", slot, 64, name, 64) == 1 && !strcmp(slot, "a/b") && !strcmp(name, "x-leonida.elf"));
	assert(!pick_payload("{\"items\":[{\"slot\":\"a", "leonida", slot, 64, name, 64) && !pick_payload("", "leonida", slot, 64, name, 64));
	fresh(); assert(!go() && !strcmp(g_did, ALL) && g_time >= 5010);
	fresh(); g_config = "{\"AUTOLOAD_ENABLED\":true,\"AUTOLOAD_LIST\":\"leonida.elf, GTA Mod Pack.elf, GTA Sliders.elf\"}"; assert(!go() && !strcmp(g_did, ALL));
	fresh(); g_procs = "{\"processes\":[{\"pid\":1,\"name\":\"Leonida.elf\"}]}"; g_debug = 1; assert(!go() && !strcmp(g_did, "datos vimod replay malice shortcuts "));
	fresh(); g_config = "{\"AUTOLOAD_ENABLED\": true, \"AUTOLOAD_LIST\": \"a.elf, Malice.elf\"}"; stops("take Malice.elf out", "");
	fresh(); g_config = NULL; stops("does not answer", "");
	fresh(); g_list = NULL; stops("could not be read", "");
	fresh(); g_list = "{\"items\":[{\"slot\":\"x\",\"filename\":\"ps5debug.elf\"}]}"; stops("Leonida is not in", "");
	fresh(); g_list = "{\"items\":[{\"slot\":\"x\",\"filename\":\"leonida.elf\"}]}"; stops("ps5debug-NG is not in", "");
	fresh(); g_vimod = 1; stops("running already", "");
	fresh(); g_game = 1; stops("GTA VI is open", "");
	fresh(); g_config = "{\"AUTOLOAD_ENABLED\":true,\"AUTOLOAD_LIST\":\"GTA Shortcuts.elf\"}"; stops("take GTA Shortcuts.elf out", "");
	fresh(); g_procs = "{\"processes\":[{\"pid\":1,\"name\":\"mod-shortcuts.elf\"}]}"; stops("Shortcuts is running already", "");
	/* one that fails never holds back the next */
	fresh(); g_fail = ELF_VIMOD; stops("Not loaded this time: VIModLoader.", ALL);
	fresh(); g_end_at = 1; g_game = 0; g_opens = 100; stops("Not loaded this time: GTA Replay.", ALL); assert(g_time >= 160);
	fresh(); g_end_at = 300; g_opens = 100; stops("Not loaded this time: GTA Replay.", ALL);
	fresh(); g_fail = ELF_REPLAY; g_opens = 100; stops("Not loaded this time: GTA Replay.", ALL);
	fresh(); g_refuse = 1; stops("Not loaded this time: GTA Replay.", ALL);
	fresh(); g_malice_bad = 1; stops("Not loaded this time: Malice.", ALL);
	fresh(); g_malice_at = 10000; stops("Not loaded this time: Malice.", ALL);
	fresh(); g_refuse = g_malice_bad = 1; stops("Not loaded this time: GTA Replay, Malice.", ALL);
	fresh(); g_no_debug = 1; stops("Not loaded this time: Malice.", "datos /loadpayload:repo/leonida%402 vimod replay /loadpayload:repo/ps5debug%403 shortcuts ");
	fresh(); g_fail = ELF_SHORTCUTS; stops("Not loaded this time: GTA Shortcuts.", ALL);
	fresh(); g_end_at = 1; g_opens = 100; g_malice_begins = 600; assert(go() == 1 && strstr(g_said, "time: GTA Replay.") && g_malice_goes == 4 && strstr(g_did, "malice malice malice malice shortcuts "));
	fresh(); g_close_at = 5050; stops("GTA VI closed", "datos /loadpayload:repo/leonida%402 vimod replay /loadpayload:repo/ps5debug%403 malice ");
	puts("order: all ok");
}
