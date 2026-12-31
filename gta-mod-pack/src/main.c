/* The console's side of order.c, and the start of it all.  The page is panel.c's. */
#include "order.h"
#include "panel.h"
#include "update.h"
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define MODE_PATH "/data/vp_mode"
#ifndef MALICE_LOG
#define MALICE_LOG "/data/malice_loader.log"
#endif
#ifndef SHORTCUTS_LOG
#define SHORTCUTS_LOG "/data/mod-shortcuts/loader.log"
#endif
#define ELF_LOADER 9021
#define LOCK 17446

typedef struct {
	char useless[45];
	char message[3075];
} notify_request_t;
int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

extern const uint8_t elf_vimod[], elf_vimod_end[], elf_replay[], elf_replay_end[], elf_malice[], elf_malice_end[],
    elf_shortcuts[], elf_shortcuts_end[], elf_sliders[], elf_sliders_end[];
time_t g_began;
static struct stat g_malice_log; /* its log before this start */
static const char *g_log = LOG_PATH;

int run_reset(int inside, int every, const char *on); /* reset.h, whose names clash with order.h's */
const char *switched_on(const char *path, char *line, int cap);
const char *reset_on(const char *on, const char *list, char *out, size_t cap);
#define AT_THE_START 2

void note(const char *text)
{
	FILE *f = fopen(g_log, "a");
	if (!f) return;
	fprintf(f, "%5ld s  %s\n", (long)(time(NULL) - g_began), text);
	fclose(f);
}
void notify(const char *text)
{
	notify_request_t request; /* two threads may tell */
	memset(&request, 0, sizeof(request));
	snprintf(request.message, sizeof(request.message), "GTA 6 Mod Manager (v" VERSION ")\n%s", text);
	sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
	note(text);
}
void tell(const char *text)
{
	notify(text);
	panel_says(text);
}
int my_address(char *out, size_t cap)
{
	struct ifaddrs *all, *a;
	int bad = -1;
	if (getifaddrs(&all)) return -1;
	for (a = all; a && bad; a = a->ifa_next) {
		if (!a->ifa_addr || a->ifa_addr->sa_family != AF_INET || !strncmp(a->ifa_name, "lo", 2)) continue;
		struct in_addr at = ((struct sockaddr_in *)a->ifa_addr)->sin_addr;
		if (at.s_addr == htonl(INADDR_ANY) || (ntohl(at.s_addr) >> 24) == 127) continue; /* 0.0.0.0: not connected yet */
		bad = !inet_ntop(AF_INET, &at, out, (socklen_t)cap);
	}
	freeifaddrs(all);
	return bad;
}
void nap(int seconds)
{
	while (seconds-- > 0) {
		panel_may_end(); /* "Stop the mods" while they are being started; nothing is held at a nap */
		sleep(1);
	}
}

static int join(int port, int seconds)
{
	struct sockaddr_in sa = {0};
	struct timeval limit = {seconds, 0};
	int s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0) return -1;
	sa.sin_family = AF_INET;
	sa.sin_port = htons((uint16_t)port);
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
	setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit));
	if (connect(s, (struct sockaddr *)&sa, sizeof(sa)) == 0) return s;
	close(s);
	return -1;
}
static int send_all(int s, const void *data, size_t n)
{
	for (const uint8_t *p = data; n;) {
		ssize_t k = write(s, p, n);
		if (k <= 0) return -1;
		p += k, n -= (size_t)k;
	}
	return 0;
}
int port_open(int port)
{
	int s = join(port, 3);
	if (s >= 0) close(s);
	return s >= 0;
}

const char *web(int port, int post, const char *path)
{
	static char answer[0x100000];
	return web_into(answer, sizeof(answer), port == MANAGER ? 60 : 5, port, post, path);
}
const char *web_into(char *answer, size_t cap, int seconds, int port, int post, const char *path)
{
	char ask[2048];
	int s = join(port, seconds), n = snprintf(ask, sizeof(ask),
	    "%s %s HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nConnection: close\r\nX-PLDMGR-Request: 1\r\nX-Mission-Replay: 1\r\nX-Body-Sliders: 1\r\n" PANEL_MARK "\r\n%s\r\n",
	    post ? "POST" : "GET", path, port, post ? "Content-Type: application/octet-stream\r\nContent-Length: 0\r\n" : "");
	if (s < 0) return NULL;
	size_t have = 0;
	if (n > 0 && n < (int)sizeof(ask) && !send_all(s, ask, (size_t)n))
		for (ssize_t k; have + 1 < cap && (k = read(s, answer + have, cap - 1 - have)) > 0;) have += (size_t)k;
	close(s);
	answer[have] = 0;
	char *body = strstr(answer, "\r\n\r\n");
	if (strncmp(answer, "HTTP/1.", 7) || strncmp(answer + 8, " 200", 4) || !body) return NULL;
	*body = 0;
	body += 4;
	if (!strcasestr(answer, "transfer-encoding: chunked")) return body;
	char *out = body, *in = body;
	for (;;) {
		char *line;
		size_t left = have - (size_t)(in - answer), size = strtoul(in, &line, 16);
		if (line == in || !size) break;
		line = strstr(line, "\r\n");
		if (!line || size > left) return NULL;
		memmove(out, line + 2, size);
		out += size;
		in = line + 2 + size;
		if (strncmp(in, "\r\n", 2)) return NULL;
		in += 2;
	}
	*out = 0;
	return body;
}

static int to_loader(const uint8_t *data, size_t n)
{
	int s = -1;
	for (int i = 0; i < 20 && s < 0; ++i) { /* right after another start it may be busy */
		if (i) usleep(250000);
		s = join(ELF_LOADER, 30);
	}
	if (s < 0) return -1;
	int bad = send_all(s, data, n);
	close(s);
	return bad;
}
int start_elf(int which)
{
	static const uint8_t *const part[][2] = {{elf_vimod, elf_vimod_end}, {elf_replay, elf_replay_end}, {elf_malice, elf_malice_end}, {elf_shortcuts, elf_shortcuts_end}, {elf_sliders, elf_sliders_end}};
	if (which == ELF_MALICE && stat(MALICE_LOG, &g_malice_log)) memset(&g_malice_log, 0, sizeof(g_malice_log));
	return to_loader(part[which][0], (size_t)(part[which][1] - part[which][0]));
}
int start_file(const char *path)
{
	struct stat is;
	int bad = -1;
	FILE *f = fopen(path, "rb");
	if (!f) return -1;
	size_t n = fstat(fileno(f), &is) || is.st_size <= 0 || is.st_size > PACK_MOST ? 0 : (size_t)is.st_size;
	uint8_t *data = n ? malloc(n) : NULL;
	if (data && fread(data, 1, n, f) == n) bad = to_loader(data, n);
	free(data);
	fclose(f);
	return bad;
}

int malice_state(void)
{
	static char text[0x10000];
	FILE *f = fopen(MALICE_LOG, "rb");
	struct stat log;
	if (!f) return MALICE_WAITS;
	/* Malice begins a new file when the old one is long */
	int same = !fstat(fileno(f), &log) && log.st_ino == g_malice_log.st_ino && log.st_size >= g_malice_log.st_size;
	fseek(f, same ? (long)g_malice_log.st_size : 0, SEEK_SET);
	size_t n = fread(text, 1, sizeof(text) - 1, f);
	fclose(f);
	text[n] = 0;
	if (strstr(text, "everything, it draws now")) return MALICE_READY;
	while (n && text[n - 1] == '\n') text[--n] = 0;
	const char *last = strrchr(text, '\n');
	last = last ? last + 1 : text;
	if (strstr(last, "not GTA VI 01.003.001") || strstr(last, "too big for the memory")) return MALICE_FAILED;
	if (strstr(last, "nothing was changed") || strstr(last, "game not running")) return MALICE_AGAIN;
	return !strncmp(last, "stopped:", 8) || strstr(last, "restart the game") ? MALICE_FAILED : MALICE_WAITS;
}

/* It begins a new log with each start. */
int shortcuts_settled(void)
{
	static char text[0x10000];
	FILE *f = fopen(SHORTCUTS_LOG, "rb");
	if (!f) return 0;
	text[fread(text, 1, sizeof(text) - 1, f)] = 0;
	fclose(f);
	return strstr(text, "hooks: render and controller in place") != NULL; /* "Ready" comes right after it, on the screen only */
}

int data_mode_on(void)
{
	char now[16] = "";
	FILE *f = fopen(MODE_PATH, "rb");
	if (f) {
		now[fread(now, 1, sizeof(now) - 1, f)] = 0;
		fclose(f);
	}
	if (!strcmp(now, "datos\n")) return 0;
	f = fopen(MODE_PATH, "wb");
	if (!f) return -1;
	int bad = fputs("datos\n", f) < 0;
	return fclose(f) || bad ? -1 : 0;
}

#ifndef TEST_WEB
int sceUserServiceInitialize(int *);
int sceSystemServiceLaunchWebBrowser(const char *);
void open_page(void)
{
	int priority = 256;
	if (game_open()) { /* not in front of the game */
		tell("The page is on port 9895 of this PS5, for your computer.");
		return;
	}
	sceUserServiceInitialize(&priority); /* fails when it is ready already */
	int bad = sceSystemServiceLaunchWebBrowser("http://127.0.0.1:9895/");
	if (!bad) return;
	char line[128];
	snprintf(line, sizeof(line), "the browser did not open: 0x%08x", (unsigned)bad);
	note(line);
	tell("The page did not open. Go to 127.0.0.1:9895 in the PS5's browser, or to port 9895 of this PS5 on your computer.");
}

static int take_lock(int lock)
{
	struct sockaddr_in sa = {0};
	sa.sin_family = AF_INET;
	sa.sin_port = htons(LOCK);
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	return bind(lock, (struct sockaddr *)&sa, sizeof(sa)) || listen(lock, 1);
}
/* The one that runs answers nothing: it hangs, or is older than its page.  Ends it and its mods, as GTA Reset does. */
static int take_over(int lock)
{
	static char settings[512], on[512];
	g_log = LOG_DIR "/reset.log";
	unlink(g_log);
	note("GTA 6 Mod Manager " VERSION ": the one that runs does not answer");
	int bad = run_reset(AT_THE_START, 1, reset_on(switched_on(SETTINGS, settings, sizeof(settings)), web(MANAGER, 0, "/list_payloads"), on, sizeof(on)));
	g_log = LOG_PATH;
	for (int i = 0; !bad && i < 20; ++i, usleep(250000))
		if (!take_lock(lock)) return 0;
	return 1;
}

int main(void)
{
	signal(SIGPIPE, SIG_IGN);
	signal(SIGHUP, SIG_IGN);
	g_began = time(NULL);
	mkdir(LOG_DIR, 0777);
	if (update_begin()) return 0;
	/* a second one would start everything twice */
	int lock = socket(AF_INET, SOCK_STREAM, 0);
	if (lock < 0) return 1;
	if (take_lock(lock)) {
		/* One that has started nothing gives way, as this may be a newer version.  Any other one shows its page. */
		int gives_way = web(PANEL_PORT, 1, "/quit") != NULL, bad = 1;
		for (int i = 0; gives_way && bad && i < 20; ++i) {
			usleep(250000);
			bad = take_lock(lock);
		}
		if (bad && !gives_way && !web(PANEL_PORT, 0, "/state")) {
			if (take_over(lock)) { /* it told why */
				update_ready();
				return 1;
			}
			bad = 0;
		}
		if (bad) {
			update_ready();
			tell("The mods are being started already, or they run. Opening the page.");
			if (web(PANEL_PORT, 0, "/state")) open_page();
			return 1;
		}
	}
	unlink(LOG_PATH);
	note("GTA 6 Mod Manager " VERSION);
	return panel_run();
}
#endif
