/* What reset.c needs from the console.  main.c has the real ones, tests/test_reset.c made-up ones. */
#ifndef RESET_H
#define RESET_H
#include <stddef.h>
#include <stdint.h>
enum { MOST = 128, REPLAY_PORT = 9896, VIMOD_PORT = 7441, PACK_PORT = 17446 };
typedef struct { int pid; char name[32]; } Proc;
typedef struct { uint64_t start, end; int runs, writes; } Range;
int list_procs(Proc *out, int cap);               /* all but this one; -1: no answer */
int list_ranges(int pid, Range *out, int cap);    /* in order of address; -1: no answer */
int read_mem(int pid, uint64_t at, void *out, size_t n); /* 0: read */
int game_open(void);
int port_taken(int port);
int file_locked(const char *path);
void ask_replay_to_stop(void);
int stop_proc(int pid);                           /* 0: it is gone */
void nap(int seconds);
void tell(const char *text);                      /* the PS5's notification, and the log */
void note(const char *text);                      /* the log only */
/* `inside`: it is the pack that does it, for its page.  `every`: also GTA Sliders, and ViceTuner and Leonida when `on` (the
 * pack's ids, as after "on=" in its settings.txt) has them, because the next Start loads only those again.  `on` NULL: all
 * are on, as without settings.  0: all are gone. */
int run_reset(int inside, int every, const char *on);

/* EVERY and after: only with `every`.  ps5debug-NG is not among them: it lives inside the system's SceShellCore. */
enum { PACK, MALICE, SHORTCUTS, REPLAY, REPLAY_MENU, VIMOD, EVERY, SLIDERS = EVERY, TUNER, LEONIDA, KINDS };
int kind_of(int pid, int everywhere);             /* one of the above, or -1 */
#endif
