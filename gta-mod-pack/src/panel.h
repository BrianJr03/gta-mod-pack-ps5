/* The control page: what is on, what runs, and the start and the end of it. */
#ifndef PANEL_H
#define PANEL_H
#include <stddef.h>
#include <time.h>
#ifndef VERSION
#define VERSION "3.25.1"
#endif
#ifndef LOG_DIR
#define LOG_DIR "/data/gta-mod-pack"
#endif
#define LOG_PATH LOG_DIR "/start.log"
#define SETTINGS LOG_DIR "/settings.txt"
#define PANEL_PORT 9895
#define PANEL_MARK "X-GTA-Mod-Pack: 1"
extern time_t g_began;             /* of the log */
int panel_run(void);               /* serves the page until something ends this program */
void panel_says(const char *text); /* what the page shows on top */
void panel_may_end(void);          /* ends the thread that starts the mods, when it was asked to */
void open_page(void);
void notify(const char *text);     /* the PS5's notification and the log, but not the page */
int my_address(char *out, size_t cap); /* of this PS5 in the home network; 0: found */
#endif
