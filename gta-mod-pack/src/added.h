/* The mods that people add themselves: which program each one is, so that Stop and Reset (reset.c, from ADDED_LIST) end it and nothing else. */
#ifndef ADDED_H
#define ADDED_H
#define ADDED 12
void added_before(void);  /* right before one is started */
void added_after(int i, int keep); /* and some seconds after it.  `keep`: "Stop the mods" and Reset leave it running */
int added_runs(int i);    /* it was started from here, and is still there */
void added_forget(int i); /* it was removed from the page: its number may go to another one */
int qssr_runs(void);      /* VI.QSSR holds its lock, UDP 127.0.0.1:47992 */
#endif
