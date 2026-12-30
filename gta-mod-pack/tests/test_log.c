/* main.c's malice_state() on a made-up log of Malice. */
#define SHORTCUTS_LOG "/tmp/gta-shortcuts-test.log"
#define MALICE_LOG "/tmp/gta-mod-pack-test.log"
#define main console_main
#include "../src/main.c"
#undef main
#include <assert.h>
const uint8_t elf_vimod[1], elf_vimod_end[1], elf_replay[1], elf_replay_end[1], elf_malice[1], elf_malice_end[1], elf_shortcuts[1], elf_shortcuts_end[1], elf_sliders[1], elf_sliders_end[1];
int sceKernelSendNotificationRequest(int a, notify_request_t *b, size_t c, int d) { (void)a, (void)b, (void)c, (void)d; return 0; }
int sceKernelGetAppInfo(pid_t a, void *b) { (void)a, (void)b; return -1; }
int fake_sysctl(void *o, size_t *l) { (void)o, (void)l; return -1; }
static uint64_t g_id = 7;
static uint8_t g_caps[16] = {1, 2};
static int g_sounds, g_buzzer_there;
static int buzzer(int v) { assert(v == 1 && g_id == 0x3800000000010003 && g_caps[15] == 255); ++g_sounds; return 0; }
intptr_t kernel_dynlib_dlsym(pid_t p, uint32_t h, const char *n) { (void)p, (void)n; assert(h == 1); return g_buzzer_there ? (intptr_t)buzzer : 0; }
uint64_t kernel_get_ucred_authid(pid_t p) { (void)p; return g_id; }
int kernel_set_ucred_authid(pid_t p, uint64_t v) { (void)p; g_id = v; return 0; }
int kernel_get_ucred_caps(pid_t p, uint8_t *c) { (void)p; memcpy(c, g_caps, 16); return 0; }
int kernel_set_ucred_caps(pid_t p, const uint8_t *c) { (void)p; memcpy(g_caps, c, 16); return 0; }
int run_order(void) { return 0; }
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
	beep();
	assert(!g_sounds);
	g_buzzer_there = 1;
	beep();
	assert(g_sounds == 2 && g_id == 7 && g_caps[0] == 1 && !g_caps[15]);
	puts("log: all ok");
}
