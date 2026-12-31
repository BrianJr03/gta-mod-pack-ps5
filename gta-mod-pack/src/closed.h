/* When GTA VI has really gone, for "Stop the mods when GTA VI closes": closed for GONE_AFTER seconds in a row, so that a
 * quick close and open again (a relaunch) doesn't count. */
#ifndef CLOSED_H
#define CLOSED_H
#include <time.h>
#ifndef GONE_AFTER
#define GONE_AFTER 10
#endif
typedef struct { int was_open; time_t closed_at; } Closed;
enum { STILL, JUST_CLOSED, BACK_AGAIN, GONE };
/* `busy`: mods are being started, run or were left (not idle, not being stopped).  `now`: seconds that never go back. */
int closed_tick(Closed *c, int busy, int open, time_t now);
#endif
