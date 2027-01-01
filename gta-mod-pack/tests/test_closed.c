/* closed.c: when GTA VI counts as gone for "Stop the mods when GTA VI closes".  Build with src/closed.c. */
#include "../src/closed.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
	Closed c = {0};
	/* idle: nothing, whatever the game does */
	assert(closed_tick(&c, 0, 1, 100) == STILL && closed_tick(&c, 0, 0, 200) == STILL);
	/* never seen open: a closed game is nothing new */
	assert(closed_tick(&c, 1, 0, 300) == STILL && closed_tick(&c, 1, 0, 400) == STILL);
	/* open, closed, gone after GONE_AFTER seconds, and only once */
	assert(closed_tick(&c, 1, 1, 500) == STILL);
	assert(closed_tick(&c, 1, 0, 503) == JUST_CLOSED);
	assert(closed_tick(&c, 1, 0, 503 + GONE_AFTER - 1) == STILL);
	assert(closed_tick(&c, 1, 0, 503 + GONE_AFTER) == GONE);
	assert(closed_tick(&c, 1, 0, 600) == STILL && closed_tick(&c, 1, 0, 700) == STILL);
	/* a relaunch: back before the time is up, so nothing; the next close counts from its own start */
	assert(closed_tick(&c, 1, 1, 800) == STILL && closed_tick(&c, 1, 0, 803) == JUST_CLOSED);
	assert(closed_tick(&c, 1, 1, 806) == BACK_AGAIN && closed_tick(&c, 1, 1, 809) == STILL);
	assert(closed_tick(&c, 1, 0, 830) == JUST_CLOSED && closed_tick(&c, 1, 0, 830 + GONE_AFTER - 1) == STILL);
	assert(closed_tick(&c, 1, 0, 830 + GONE_AFTER) == GONE);
	/* stopped by hand in between (not busy): forgotten */
	assert(closed_tick(&c, 1, 1, 900) == STILL && closed_tick(&c, 1, 0, 903) == JUST_CLOSED);
	assert(closed_tick(&c, 0, 0, 906) == STILL && closed_tick(&c, 1, 0, 903 + GONE_AFTER) == STILL);
	/* a clock at 0 still counts */
	c = (Closed){0};
	assert(closed_tick(&c, 1, 1, 0) == STILL && closed_tick(&c, 1, 0, 0) == JUST_CLOSED && closed_tick(&c, 1, 0, GONE_AFTER + 1) == GONE);
	puts("closed: all ok");
	return 0;
}
