/* What the order needs from the console.  main.c has the real ones, tests/test_order.c made-up answers. */
#ifndef ORDER_H
#define ORDER_H
#include <stddef.h>
enum { MANAGER = 8084, REPLAY = 9896, DEBUGGER = 744, SLIDERS_PAGE = 9897, VIMOD_LOCK = 7441 };
enum { ELF_VIMOD, ELF_REPLAY, ELF_MALICE, ELF_SHORTCUTS, ELF_SLIDERS };
/* The answer's body, 0-terminated, in a buffer that the next call uses again; NULL when it is not a 200. */
const char *web(int port, int post, const char *path);
int port_open(int port);
int start_elf(int which); /* 0: handed to the ELF loader */
int game_open(void);
/* By its log since start_elf(ELF_MALICE).  AGAIN: it could not begin yet and changed nothing. */
enum { MALICE_WAITS, MALICE_READY, MALICE_AGAIN, MALICE_FAILED };
int malice_state(void);
int shortcuts_settled(void); /* by its log: it is in the game */
int data_mode_on(void); /* 0: /data/vp_mode says "datos" */
void nap(int seconds);
void tell(const char *text); /* the PS5's notification, and the log */
void note(const char *text); /* the log only */
/* What can be switched on and off.  GAME is not a mod: it is the wait for the person to open it. */
enum { M_REPLAY, M_SLIDERS, M_SHORTCUTS, M_VIMOD, M_MALICE, M_LEONIDA, M_TUNER, M_DEBUG, MODS, M_GAME = MODS };
/* STAYS: switched off, but it runs since before and only a restart of the PS5 ends it. */
enum { S_OFF, S_NEXT, S_STARTING, S_RUNS, S_FAILED, S_STAYS };
void mod_is(int mod, int state); /* for the page */
/* PART: some did not load.  REFUSED: nothing was started.  LEFT: mods run since before.  CLOSED: the game was closed. */
enum { DONE, PART, REFUSED, LEFT, CLOSED };
int run_order(const int *on); /* on[MODS]; ps5debug-NG follows Malice */

/* for the test */
int pick_payload(const char *json, const char *word, char *slot, size_t slot_cap, char *name, size_t name_cap);
#endif
