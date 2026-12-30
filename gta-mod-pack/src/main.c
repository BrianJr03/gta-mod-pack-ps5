/* The console's side of order.c. */
#include "order.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/user.h>
#include <time.h>
#include <unistd.h>

#include <ps5/kernel.h>

#define VERSION "3.14"
#define LOG_DIR "/data/gta-mod-pack"
#define LOG_PATH LOG_DIR "/start.log"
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
int sceKernelGetAppInfo(pid_t, void *);

extern const uint8_t elf_vimod[], elf_vimod_end[], elf_replay[], elf_replay_end[], elf_malice[], elf_malice_end[],
    elf_shortcuts[], elf_shortcuts_end[], elf_sliders[], elf_sliders_end[];
static time_t g_began;
static struct stat g_malice_log; /* its log before this start */

void note(const char *text)
{
	FILE *f = fopen(LOG_PATH, "a");
	if (!f) return;
	fprintf(f, "%5ld s  %s\n", (long)(time(NULL) - g_began), text);
	fclose(f);
}
void tell(const char *text)
{
	static notify_request_t request;
	memset(&request, 0, sizeof(request));
	snprintf(request.message, sizeof(request.message), "GTA Mod Pack (v" VERSION ")\n%s", text);
	sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
	note(text);
}
void nap(int seconds) { sleep((unsigned)seconds); }

/* The controller can only be made to vibrate by the program that is in front, so the console's own beeper it is.  Its
 * call needs a system program's rights, which are given back at once.  Looked up here and not linked: a firmware
 * without it only has no beep.  Nothing is heard when beeps are off in the PS5's settings. */
void beep(void)
{
	static const uint8_t all[16] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255};
	uint8_t caps[16];
	char line[96];
	pid_t me = getpid();
	intptr_t at = kernel_dynlib_dlsym(me, 1, "sceKernelIccSetBuzzer"); /* 1: libkernel */
	uint64_t id = kernel_get_ucred_authid(me);
	if (at <= 0x10000 || (uint64_t)at >> 47 || !id || kernel_get_ucred_caps(me, caps)) {
		note("no beep: the console's call was not found");
		return;
	}
	int bad = kernel_set_ucred_authid(me, 0x3800000000010003) || kernel_set_ucred_caps(me, all);
	if (!bad)
		for (int i = 0; i < 2 && !bad; ++i) {
			if (i) usleep(350000);
			bad = ((int (*)(int))at)(1);
		}
	int left = kernel_set_ucred_caps(me, caps) | kernel_set_ucred_authid(me, id);
	snprintf(line, sizeof(line), "beep: %#x%s", (unsigned)bad, left ? ", rights not given back" : "");
	note(line);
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
	char ask[2048];
	int s = join(port, port == MANAGER ? 60 : 5), n = snprintf(ask, sizeof(ask),
	    "%s %s HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nConnection: close\r\nX-PLDMGR-Request: 1\r\nX-Mission-Replay: 1\r\n%s\r\n",
	    post ? "POST" : "GET", path, port, post ? "Content-Type: application/octet-stream\r\nContent-Length: 0\r\n" : "");
	if (s < 0) return NULL;
	size_t have = 0;
	if (n > 0 && n < (int)sizeof(ask) && !send_all(s, ask, (size_t)n))
		for (ssize_t k; have + 1 < sizeof(answer) && (k = read(s, answer + have, sizeof(answer) - 1 - have)) > 0;) have += (size_t)k;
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

int start_elf(int which)
{
	static const uint8_t *const part[][2] = {{elf_vimod, elf_vimod_end}, {elf_replay, elf_replay_end}, {elf_malice, elf_malice_end}, {elf_shortcuts, elf_shortcuts_end}, {elf_sliders, elf_sliders_end}};
	if (which == ELF_MALICE && stat(MALICE_LOG, &g_malice_log)) memset(&g_malice_log, 0, sizeof(g_malice_log));
	int s = -1;
	for (int i = 0; i < 20 && s < 0; ++i) { /* right after another start it may be busy */
		if (i) usleep(250000);
		s = join(ELF_LOADER, 30);
	}
	if (s < 0) return -1;
	int bad = send_all(s, part[which][0], (size_t)(part[which][1] - part[which][0]));
	close(s);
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

static int is_gta(pid_t pid)
{
	uint8_t info[0x200] = {0};
	if (pid <= 0 || sceKernelGetAppInfo(pid, info) != 0) return 0;
	for (int i = 0; i < 0x80; ++i)
		if (!memcmp(info + i, "PPSA38500", 9) || !memcmp(info + i, "PPSA01547", 9)) return 1;
	return 0;
}
int game_open(void)
{
	int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0}, found = 0;
	size_t len = 0;
	if (sysctl(mib, 4, NULL, &len, NULL, 0) != 0 || !len) return 0;
	len += len >> 2;
	uint8_t *all = malloc(len);
	if (all && sysctl(mib, 4, all, &len, NULL, 0) == 0)
		for (size_t at = 0; !found && at + sizeof(struct kinfo_proc) <= len;) {
			const struct kinfo_proc *p = (const struct kinfo_proc *)(all + at);
			if (p->ki_structsize <= 0) break;
			found = !strcmp(p->ki_comm, "eboot.bin") && is_gta(p->ki_pid);
			at += (size_t)p->ki_structsize;
		}
	free(all);
	return found;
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

int main(void)
{
	signal(SIGPIPE, SIG_IGN);
	signal(SIGHUP, SIG_IGN);
	g_began = time(NULL);
	mkdir(LOG_DIR, 0777);
	/* a second one would start everything twice */
	struct sockaddr_in sa = {0};
	int lock = socket(AF_INET, SOCK_STREAM, 0);
	sa.sin_family = AF_INET;
	sa.sin_port = htons(LOCK);
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (lock < 0 || bind(lock, (struct sockaddr *)&sa, sizeof(sa)) || listen(lock, 1)) {
		tell("The mods are being started already.");
		return 1;
	}
	unlink(LOG_PATH);
	note("GTA Mod Pack " VERSION);
	int result = run_order();
	close(lock);
	return result;
}
