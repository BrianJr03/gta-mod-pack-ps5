/* main.c's malice_ready() on a made-up log of Malice. */
#define MALICE_LOG "/tmp/gta-mod-pack-test.log"
#define main console_main
#include "../src/main.c"
#undef main
#include <assert.h>
const uint8_t elf_vimod[1], elf_vimod_end[1], elf_replay[1], elf_replay_end[1], elf_malice[1], elf_malice_end[1], elf_shortcuts[1], elf_shortcuts_end[1];
int sceKernelSendNotificationRequest(int a, notify_request_t *b, size_t c, int d) { (void)a, (void)b, (void)c, (void)d; return 0; }
int sceKernelGetAppInfo(pid_t a, void *b) { (void)a, (void)b; return -1; }
int fake_sysctl(void *o, size_t *l) { (void)o, (void)l; return -1; }
int run_order(void) { return 0; }
static void add(const char *how, const char *text) { FILE *f = fopen(MALICE_LOG, how); assert(f); fputs(text, f); fclose(f); }
int main(void)
{
	remove(MALICE_LOG);
	assert(!malice_ready());
	add("w", "now: everything, it draws now, 0.0 s in\n"); /* of the time before */
	assert(!stat(MALICE_LOG, &g_malice_log));
	assert(!malice_ready());
	add("a", "now: controller and screen, nothing drawn yet\nstopped: you are not in the world yet\n");
	assert(!malice_ready());
	add("a", "now: everything, it draws now, 0.0 s in\n");
	assert(malice_ready());
	assert(!rename(MALICE_LOG, MALICE_LOG ".old"));
	assert(!malice_ready());
	add("w", "pid 1\n"); /* it began a new one */
	assert(!malice_ready());
	add("a", "now: everything, it draws now, 0.0 s in\n");
	assert(malice_ready());
	remove(MALICE_LOG);
	remove(MALICE_LOG ".old");
	puts("log: all ok");
}
