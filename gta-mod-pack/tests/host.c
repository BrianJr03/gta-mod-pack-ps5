/* What only the console has, so that the real main.c runs on a computer: tests/test_update.sh. */
#include "../src/reset.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
static void line(const char *a, const char *b) { FILE *f = fopen(LOG_DIR "/console", "a"); if (f) fprintf(f, "%s %s\n", a, b), fclose(f); }
int sceKernelSendNotificationRequest(int a, void *r, size_t n, int b) { (void)a, (void)n, (void)b; line("TELL", (char *)r + 45); return 0; }
int sceUserServiceInitialize(int *p) { (void)p; return 0; }
int sceSystemServiceLaunchWebBrowser(const char *u) { line("BROWSER", u); return 0; }
int game_open(void) { return 0; }
int list_procs(Proc *o, int c) { (void)o, (void)c; return 0; }
int list_ranges(int p, Range *o, int c) { (void)p, (void)o, (void)c; return -1; }
int read_mem(int p, uint64_t a, void *o, size_t n) { (void)p, (void)a, (void)o, (void)n; return -1; }
int port_taken(int p) { (void)p; return 0; }
int file_locked(const char *p) { (void)p; return 0; }
void ask_replay_to_stop(void) {}
int stop_proc(int p) { (void)p; return 0; }
int qssr_runs(void) { return 0; }
long booted(void) { return 1; }
#ifdef BROKEN
__attribute__((constructor)) static void broken(void) { _exit(3); }
#endif
