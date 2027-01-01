#include "closed.h"

int closed_tick(Closed *c, int busy, int open, time_t now)
{
	if (!busy) {
		*c = (Closed){0};
		return STILL;
	}
	if (open) {
		int back = c->closed_at != 0;
		c->was_open = 1, c->closed_at = 0;
		return back ? BACK_AGAIN : STILL;
	}
	if (!c->was_open) return STILL;
	if (!c->closed_at) {
		c->closed_at = now > 0 ? now : 1;
		return JUST_CLOSED;
	}
	if (now - c->closed_at < GONE_AFTER) return STILL;
	*c = (Closed){0};
	return GONE;
}
