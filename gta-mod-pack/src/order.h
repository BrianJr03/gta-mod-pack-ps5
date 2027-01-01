/* What the order needs from the console.  main.c has the real ones, tests/test_order.c made-up answers. */
#ifndef ORDER_H
#define ORDER_H
#include <stddef.h>
enum { MANAGER = 8084, REPLAY = 9896, DEBUGGER = 744, SLIDERS_PAGE = 9897, VIMOD_LOCK = 7441 };
enum { ELF_VIMOD, ELF_REPLAY, ELF_MALICE, ELF_SHORTCUTS, ELF_SLIDERS };
/* The answer's body, 0-terminated, in a buffer that the next call uses again; NULL when it is not a 200. */
const char *web(int port, int post, const char *path);
const char *web_into(char *out, size_t cap, int seconds, int port, int post, const char *path); /* for the page's thread */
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
/* A mod that somebody added.  `mod`: its number in the order, above M_GAME. */
typedef struct { int mod, index; char slot[128], file[128], name[64]; } Extra;
/* on[MODS]; ps5debug-NG follows Malice.  `order`: all of them with M_GAME, which means "the save is loaded", then -1.
 * M_MALICE has to come after M_GAME.  `extra`: the added ones that are on. */
int run_order(const int *on, const int *order, const Extra *extra, int extras);

/* `path`: where Payload Manager keeps the file, "" when it did not say or it was too long. */
typedef struct { char slot[128], file[128], name[64], author[64], version[32], path[384]; } Listed;
int read_payloads(const char *json, Listed *out, int cap); /* all of Payload Manager's list */
/* The place in the list of an added one: the same slot, or else the newest file of that name.  -1: not there. */
int find_listed(const Listed *all, int n, const char *slot, const char *file);
int is_ours(const char *file); /* the pack itself, or one that it starts anyway */
/* VI.QSSR, by an added mod's file or slot: Stop and Reset leave it running, and only "Stop the mods when GTA VI closes"
 * ends it, when the person asks for that. */
int once_per_session(const char *file, const char *slot);
int file_gone(const char *path); /* 1 only when nothing is at that path any more; 0 when it is there, or not known */

/* for the test */
int pick_payload(const char *json, const char *word, char *slot, size_t slot_cap, char *name, size_t name_cap);
#endif
