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
/* `inside`: who does it, one of the three below.  `every`: also GTA Sliders, and ViceTuner and Leonida when `on` (the
 * pack's ids, as after "on=" in its settings.txt) has them, because the next Start loads only those again.  `on` NULL: all
 * are on, as without settings.  0: all are gone. */
int run_reset(int inside, int every, const char *on);
/* The same, with the added mods to end picked one by one (for "Stop the mods when GTA VI closes"): bit i of `added` for
 * number i in ADDED_LIST, whether or not it is kept otherwise, and with `qssr` also a VI.QSSR that was started by hand.
 * NULL: as run_reset(), the kept ones stay. */
typedef struct { unsigned added; int qssr; } Picked;
int run_reset_picked(int inside, int every, const char *on, const Picked *pick);
/* Programs of the jailbreak, by a word of their name: never looked into, never ended.  The pack's added.c uses it too. */
int stays_by_name(const char *name);
enum { BY_GTA_RESET, FOR_THE_PAGE, AT_THE_START }; /* the last: the pack, as it starts, when the one that runs doesn't answer */

/* EVERY and after: only with `every`.  ps5debug-NG is not among them: it lives inside the system's SceShellCore. */
/* QSSR, VI.QSSR, is left running: it waits for every new run of the game.  Only run_reset_picked() with `qssr` ends it. */
enum { PACK, MALICE, SHORTCUTS, REPLAY, REPLAY_MENU, VIMOD, EVERY, SLIDERS = EVERY, TUNER, LEONIDA, QSSR, KINDS };
int kind_of(int pid, int everywhere);             /* one of the above, or -1 */

/* The added mods that the pack started, in ADDED_LIST, so that GTA Reset and the next start of the pack know them too.
 * Its first line is booted(): after a restart of the PS5 the list is of no use.  `keep`: left running unless picked (VI.QSSR). */
#define ADDED_MOST 12
typedef struct { Proc p; int keep; } Added;
extern const char ADDED_LIST[];                   /* each program's own path */
long booted(void);                                /* when the PS5 started; 0: not known */
void added_read(Added *out);                      /* ADDED_MOST of them; pid 0: none */
void added_write(const Added *in);
int qssr_runs(void);                              /* VI.QSSR holds its lock, UDP 127.0.0.1:47992 */
/* The ids after "on=" in settings.txt at `path`, which the pack's next Start goes by.  NULL: none are saved, so all are on. */
const char *switched_on(const char *path, char *line, int cap);
/* `on` without ViceTuner and Leonida when Payload Manager's `list` (NULL: no answer) has no file of theirs: the next Start
 * could not load them again, so Reset leaves them.  `on` NULL: all.  The same for the pack's page and for GTA Reset. */
const char *reset_on(const char *on, const char *list, char *out, size_t cap);
#endif
