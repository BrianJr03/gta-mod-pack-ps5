/* main.c's web() against a plain web server on this computer. */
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
int main(int c, char **v)
{
	(void)c;
	int port = atoi(v[1]);
	const char *a = web(port, 0, "/plain");
	assert(a && !strcmp(a, "{\"a\":1}"));
	a = web(port, 0, "/chunked");
	assert(a && !strcmp(a, "hello, all of it"));
	a = web(port, 1, "/post");
	assert(a && !strcmp(a, "0 1"));
	assert(!web(port, 0, "/missing") && !web(1, 0, "/"));
	puts("web: all ok");
}
