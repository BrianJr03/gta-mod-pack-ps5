/* The real panel.c, order.c, reset.c and page on a computer, with a made-up console.  /tmp/fake/game: the game is open;
 * /tmp/fake/malice-fails: Malice doesn't load.  A second of waiting takes SLOW milliseconds. */
#include "../src/order.h"
#include "../src/panel.h"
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
time_t g_began;
static volatile int vimod, rep, sliders, debug, leonida, tuner, starts;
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
const char *web(int port, int post, const char *path)
{
	if (port == 9897) return sliders = 0, "";
	if (port == 9896) return !rep ? NULL : game_open() ? "{\"world\":true}" : "{\"world\":false,\"text\":\"waiting\"}";
	if (post) { if (strstr(path, "debug")) debug = 1; if (strstr(path, "leonida")) leonida = 1; if (strstr(path, "vice")) tuner = 1; return "{}"; }
	if (!strcmp(path, "/get_config")) return "{\"AUTOLOAD_ENABLED\":false}";
	if (!strcmp(path, "/list_payloads")) return "{\"items\":[{\"slot\":\"leonida\",\"filename\":\"leonida.elf\"},{\"slot\":\"debug\",\"filename\":\"ps5debug.elf\"}]}";
	return leonida ? "{\"processes\":[{\"name\":\"leonida.elf\"}]}" : "{}";
}
void open_page(void) { puts("page"); fflush(stdout); }
/* reset.c: the mods are gone after it looked twice */
int list_procs(Proc *o, int c) { (void)o, (void)c; vimod = rep = 0; return 0; }
int list_ranges(int p, Range *o, int c) { (void)p, (void)o, (void)c; return -1; }
int read_mem(int p, uint64_t a, void *o, size_t n) { (void)p, (void)a, (void)o, (void)n; return -1; }
int port_taken(int p) { return p == 7441 ? vimod : p == 9896 ? rep : 0; }
int file_locked(const char *p) { (void)p; return 0; }
void ask_replay_to_stop(void) {}
int stop_proc(int p) { (void)p; return 0; }
int main(void) { g_began = time(NULL); mkdir(LOG_DIR, 0777); vimod = getenv("LEFT") != NULL; return panel_run(); }
