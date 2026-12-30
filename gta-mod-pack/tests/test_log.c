/* main.c's malice_state() on a made-up log of Malice. */
#define SHORTCUTS_LOG "/tmp/gta-shortcuts-test.log"
#define MALICE_LOG "/tmp/gta-mod-pack-test.log"
#define TEST_WEB
#define main console_main
#include "../src/main.c"
#undef main
#include <assert.h>
const uint8_t elf_vimod[1], elf_vimod_end[1], elf_replay[1], elf_replay_end[1], elf_malice[1], elf_malice_end[1], elf_shortcuts[1], elf_shortcuts_end[1], elf_sliders[1], elf_sliders_end[1];
int sceKernelSendNotificationRequest(int a, notify_request_t *b, size_t c, int d) { (void)a, (void)b, (void)c, (void)d; return 0; }
int sceKernelGetAppInfo(pid_t a, void *b) { (void)a, (void)b; return -1; }
int fake_sysctl(void *o, size_t *l) { (void)o, (void)l; return -1; }
void panel_says(const char *t) { (void)t; }
void panel_may_end(void) {}
int game_open(void) { return 0; }
int panel_run(void) { return 0; }
static void add(const char *how, const char *text) { FILE *f = fopen(MALICE_LOG, how); assert(f); fputs(text, f); fclose(f); }
int main(void)
{
	remove(MALICE_LOG);
	assert(malice_state() != MALICE_READY);
	add("w", "now: everything, it draws now, 0.0 s in\n"); /* of the time before */
	assert(!stat(MALICE_LOG, &g_malice_log));
	assert(malice_state() != MALICE_READY);
	add("a", "now: controller and screen, nothing drawn yet\n");
	assert(malice_state() == MALICE_WAITS);
	add("a", "stopped: you are not in the world yet, nothing was changed\n");
	assert(malice_state() == MALICE_AGAIN);
	add("a", "pid 357, ps5debug ok\n");
	assert(malice_state() == MALICE_WAITS);
	add("a", "game not running\n");
	assert(malice_state() == MALICE_AGAIN);
	add("a", "stopped: not GTA VI 01.003.001, or an unknown mod is in it, nothing was changed\n");
	assert(malice_state() == MALICE_FAILED);
	add("a", "stopped: the game's heap gave nothing, menu not connected - restart the game\n");
	assert(malice_state() == MALICE_FAILED);
	assert(malice_state() != MALICE_READY);
	add("a", "now: everything, it draws now, 0.0 s in\n");
	assert(malice_state() == MALICE_READY);
	assert(!rename(MALICE_LOG, MALICE_LOG ".old"));
	assert(malice_state() != MALICE_READY);
	add("w", "pid 1\n"); /* it began a new one */
	assert(malice_state() != MALICE_READY);
	add("a", "now: everything, it draws now, 0.0 s in\n");
	assert(malice_state() == MALICE_READY);
	remove(MALICE_LOG);
	remove(MALICE_LOG ".old");
	remove(SHORTCUTS_LOG);
	assert(!shortcuts_settled());
	FILE *f = fopen(SHORTCUTS_LOG, "w");
	fputs("wait: nothing changed for 45 seconds\n", f), fflush(f);
	assert(!shortcuts_settled());
	fputs("hooks: render and controller in place\n", f), fclose(f);
	assert(shortcuts_settled());
	remove(SHORTCUTS_LOG);
	puts("log: all ok");
}
