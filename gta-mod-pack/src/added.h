/* The mods that people add themselves: which program each one is, so that "Stop the mods" ends it and nothing else. */
#ifndef ADDED_H
#define ADDED_H
#define ADDED 12
void added_before(void);  /* right before one is started */
void added_after(int i);  /* and some seconds after it */
int added_runs(int i);    /* it was started from here, and is still there */
int added_stop(void);     /* how many could not be ended */
#endif
