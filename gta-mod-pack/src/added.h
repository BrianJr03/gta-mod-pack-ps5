/* The mods that people add themselves: which program each one is, so that Stop and Reset (reset.c, from ADDED_LIST) end it and nothing else. */
#ifndef ADDED_H
#define ADDED_H
#define ADDED 12
#include <stddef.h>
void added_before(void);  /* right before one is started */
void added_after(int i, int keep); /* and some seconds after it.  `keep`: "Stop the mods" and Reset leave it running */
int added_runs(int i);    /* it was started from here, and is still there */
void added_forget(int i); /* it was removed from the page: its number may go to another one */
int qssr_runs(void);      /* VI.QSSR holds its lock, UDP 127.0.0.1:47992 */
/* After the shared reset, for "Stop the mods when GTA VI closes": also ends the added mods in `which` (one bit each) that
 * the reset leaves running, and with `qssr` a VI.QSSR that was started by hand.  The names of those that still run go to
 * `stuck`.  -1: the game was opened. */
int added_stop(unsigned which, int qssr, char *stuck, size_t cap);
#endif
