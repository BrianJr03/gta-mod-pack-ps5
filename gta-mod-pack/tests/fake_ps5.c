/* The real panel.c, order.c, reset.c and page on a computer, with a made-up console.  /tmp/fake/game: the game is open;
 * /tmp/fake/malice-fails: Malice doesn't load.  HAND_LEONIDA: Leonida runs, started by hand, and is not in the list.
 * QSSR: VI.QSSR.elf is in the list; QSSR_RUNS: it runs since before (pid 88); QSSR_HARD: it can't be stopped.
 * /tmp/fake/reopen: the game opens again at the next stopped program.  BOOT: when the PS5 started.  A second of waiting takes SLOW milliseconds.
 * FPS: the file of an added mod, made at the start; delete it to make that mod missing.  TUNER: ViceTuner and VI.QSSR are in Payload Manager's list too. */
#include "../src/added.h"
#include "../src/order.h"
#include "../src/panel.h"
#include "../src/update.h"
#define REPLAY KIND_REPLAY
#include "../src/reset.h"
#undef REPLAY

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#ifndef SLOW
#define SLOW 25
#endif
#define FPS "/tmp/fake/pl/fps.elf"
time_t g_began;
static volatile int mine, vimod, rep, sliders, debug, leonida, tuner, starts, qssr;
static int file(const char *p) { struct stat s; return !stat(p, &s); }
void note(const char *t) { FILE *f = fopen(LOG_PATH, "a"); if (!f) return; fprintf(f, "%5ld s  %s\n", (long)(time(NULL) - g_began), t); fclose(f); }
void notify(const char *t) { note(t); FILE *f = fopen("/tmp/fake/notified", "a"); if (f) fprintf(f, "%s\n", t), fclose(f); }
int my_address(char *o, size_t c) { return getenv("OFFLINE") ? -1 : (snprintf(o, c, "192.0.2.7"), 0); }
void tell(const char *t) { notify(t); panel_says(t); }
void nap(int s) { while (s-- > 0) { panel_may_end(); usleep(SLOW * 1000); } }
int game_open(void) { return file("/tmp/fake/game"); }
int data_mode_on(void) { return 0; }
int shortcuts_settled(void) { return 1; }
int malice_state(void) { return file("/tmp/fake/malice-fails") ? MALICE_FAILED : MALICE_READY; }
int port_open(int p) { return p == 7441 ? vimod : p == 9896 ? rep : p == 9897 ? sliders : debug; }
int start_elf(int w) { if (w == ELF_VIMOD) vimod = 1; if (w == ELF_REPLAY) rep = 1; if (w == ELF_SLIDERS) sliders = 1; printf("start %d\n", w); fflush(stdout); return 0; }
const char *web_into(char *o, size_t c, int s, int port, int post, const char *path) { (void)s; const char *a = web(port, post, path); if (a) snprintf(o, c, "%s", a); return a ? o : NULL; }
const char *web(int port, int post, const char *path)
{
	if (port == 9897) return sliders = 0, "";
	if (port == 9896) return !rep ? NULL : game_open() ? "{\"world\":true}" : "{\"world\":false,\"text\":\"waiting\"}";
	if (post) { printf("load %s\n", path + 13); fflush(stdout); if (strstr(path, "my-mod")) mine = 1; if (strstr(path, "debug")) debug = 1; if (strstr(path, "leonida")) leonida = 1; if (strstr(path, "vice")) tuner = 1; if (strcasestr(path, "qssr")) qssr = 1; return "{}"; }
	if (!strcmp(path, "/get_config")) return "{\"AUTOLOAD_ENABLED\":false}";
	if (!strcmp(path, "/list_payloads") && getenv("HAND_LEONIDA")) return "{\"items\":[{\"slot\":\"debug\",\"filename\":\"ps5debug.elf\"}]}";
	if (!strcmp(path, "/list_payloads") && getenv("QSSR")) return "{\"items\":[{\"slot\":\"local/VI.QSSR\",\"filename\":\"VI.QSSR.elf\"},{\"slot\":\"leonida\",\"filename\":\"leonida.elf\"},{\"slot\":\"local/my-mod\",\"filename\":\"My Mod_v1.2.elf\"}]}";
	if (!strcmp(path, "/list_payloads") && getenv("TUNER")) return "{\"items\":[{\"slot\":\"leonida\",\"filename\":\"leonida.elf\"},{\"slot\":\"debug\",\"filename\":\"ps5debug.elf\"},{\"slot\":\"vicetuner\",\"filename\":\"ViceTuner_v2.4.4.elf\"},{\"slot\":\"local/qssr\",\"filename\":\"vi-qssr.elf\",\"name\":\"VI.QSSR\"},{\"slot\":\"local/my-mod\",\"filename\":\"My Mod_v1.2.elf\"}]}";
	if (!strcmp(path, "/list_payloads")) return "{\"items\":[{\"slot\":\"leonida\",\"filename\":\"leonida.elf\"},{\"slot\":\"debug\",\"filename\":\"ps5debug.elf\"},{\"slot\":\"local/my-mod\",\"filename\":\"My Mod_v1.2.elf\"},{\"slot\":\"repo/fps@1\",\"path\":\"" FPS "\",\"name\":\"FPS <Counter>\",\"author\":\"Somebody\",\"filename\":\"fps.elf\"},{\"slot\":\"local/pack\",\"filename\":\"GTA Mod Pack.elf\"},{\"slot\":\"repo/gta6-mod-manager@1\",\"name\":\"GTA 6 Mod Manager\",\"filename\":\"GTA6 MM.elf\"}]}";
	if (tuner && leonida) return "{\"processes\":[{\"name\":\"ViceTuner_v2.4.4.elf\"},{\"name\":\"leonida.elf\"}]}";
	if (tuner) return "{\"processes\":[{\"name\":\"ViceTuner_v2.4.4.elf\"}]}";
	return leonida ? "{\"processes\":[{\"name\":\"leonida.elf\"}]}" : "{}";
}
void open_page(void) { puts("page"); fflush(stdout); }
/* reset.c: the mods are gone after it looked twice.  Leonida (145) and VI.QSSR (88, with one of Leonida's texts too) are
 * known by their texts. */
static const char LEONIDA_MEM[64] = "Leonida Enhanced: \0/data/leonida-ee/settings.txt";
static const char QSSR_MEM[96] = "[VI.QSSR] %s\n\0/data/VI-QSSR/payload.log\0/data/leonida-ee/settings.txt";
static const char *mem_of(int p, size_t *n) { *n = p == 145 ? sizeof(LEONIDA_MEM) : sizeof(QSSR_MEM); return p == 145 ? LEONIDA_MEM : p == 88 ? QSSR_MEM : NULL; }
int qssr_runs(void) { return qssr; }
long booted(void) { return getenv("BOOT") ? atol(getenv("BOOT")) : 1; }
int list_procs(Proc *o, int c) { (void)c; int n = 1; o[0].pid = 5; strcpy(o[0].name, "eboot.bin"); if (mine) o[n].pid = 77, strcpy(o[n++].name, "payload.elf"); if (leonida) o[n].pid = 145, strcpy(o[n++].name, "leonida-ee.elf"); if (qssr) o[n].pid = 88, strcpy(o[n++].name, "VI.QSSR.elf"); return n; }
int list_ranges(int p, Range *o, int c) { (void)c; size_t n; if (!mem_of(p, &n)) return -1; o[0] = (Range){0x1000, 0x1000 + n, 1, 1}; return 1; }
int read_mem(int p, uint64_t a, void *o, size_t n) { size_t has; const char *m = mem_of(p, &has); if (!m || a < 0x1000 || a - 0x1000 + n > has) return -1; memcpy(o, m + (a - 0x1000), n); return 0; }
int port_taken(int p) { int is = p == 7441 ? vimod : p == 9896 ? rep : 0; if (p == 7441) vimod = 0; else rep = 0; return is; }
int file_locked(const char *p) { (void)p; return 0; }
void ask_replay_to_stop(void) {}
int stop_proc(int p)
{
	if (p == 88 && getenv("QSSR_HARD")) return -1;
	printf("stopped %d\n", p); fflush(stdout); if (p == 77) mine = 0; if (p == 145) leonida = 0; if (p == 88) qssr = 0;
	if (!unlink("/tmp/fake/reopen")) fclose(fopen("/tmp/fake/game", "w")); /* the game is opened again while they are stopped */
	return 0;
}
int start_file(const char *p) { (void)p; return -1; }
int main(void) { g_began = time(NULL); mkdir(LOG_DIR, 0777); mkdir("/tmp/fake/pl", 0777); FILE *f = fopen(FPS, "a"); if (f) fclose(f); vimod = getenv("LEFT") != NULL; leonida = getenv("HAND_LEONIDA") != NULL; qssr = getenv("QSSR_RUNS") != NULL; if (update_begin()) return 0; return panel_run(); }
