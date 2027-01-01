/* The console's side of reset.c, for the pack and for GTA Reset (gta-reset/). */
#include "reset.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/proc.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/user.h>
#include <unistd.h>
#include <ps5/mdbg.h>

int sceKernelGetAppInfo(pid_t, void *);

/* The kernel's records of processes, or of the memory of one.  Free it; NULL when there is no answer. */
static uint8_t *ask_kernel(int what, int pid, size_t *len)
{
	int mib[4] = {CTL_KERN, KERN_PROC, what, pid};
	for (int go = 0; go < 3; ++go) {
		*len = 0;
		if (sysctl(mib, 4, NULL, len, NULL, 0) || !*len) return NULL;
		*len += *len / 4 + 8192; /* more may come in the meantime */
		uint8_t *all = malloc(*len);
		if (!all) return NULL;
		if (!sysctl(mib, 4, all, len, NULL, 0)) return all;
		free(all);
	}
	return NULL;
}
static int ending(const struct kinfo_proc *p) { return p->ki_stat == SZOMB || (p->ki_flag & P_WEXIT); }

/* All that run, or with `gta` only GTA VI. */
static int look_through(Proc *out, int cap, int gta)
{
	size_t len;
	uint8_t *all = ask_kernel(KERN_PROC_PROC, 0, &len);
	int n = 0;
	if (!all) return -1;
	for (size_t at = 0; at + sizeof(struct kinfo_proc) <= len && n < cap;) {
		const struct kinfo_proc *p = (const struct kinfo_proc *)(all + at);
		if (p->ki_structsize < (int)sizeof(*p)) break;
		at += (size_t)p->ki_structsize;
		if (p->ki_pid <= 0 || p->ki_pid == getpid()) continue;
		if (gta) { /* also while it closes: its mods are not done with it before it is gone */
			uint8_t info[0x200] = {0};
			int is = 0;
			if (strcmp(p->ki_comm, "eboot.bin") || p->ki_stat == SZOMB || sceKernelGetAppInfo(p->ki_pid, info)) continue;
			for (int i = 0; i < 0x80 && !is; ++i) is = !memcmp(info + i, "PPSA38500", 9) || !memcmp(info + i, "PPSA01547", 9);
			if (!is) continue;
		} else if (ending(p)) continue;
		out[n].pid = p->ki_pid;
		snprintf(out[n++].name, sizeof(out->name), "%.*s", (int)sizeof(p->ki_comm), p->ki_comm);
	}
	free(all);
	return n;
}
int list_procs(Proc *out, int cap) { return look_through(out, cap, 0); }
int game_open(void)
{
	Proc one;
	return look_through(&one, 1, 1) > 0;
}

int list_ranges(int pid, Range *out, int cap)
{
	const size_t head = offsetof(struct kinfo_vmentry, kve_path);
	size_t len;
	uint8_t *all = ask_kernel(KERN_PROC_VMMAP, pid, &len);
	int n = 0;
	if (!all) return -1;
	for (size_t at = 0; at + head <= len && n < cap;) {
		struct kinfo_vmentry e;
		memcpy(&e, all + at, head);
		if (e.kve_structsize < (int)offsetof(struct kinfo_vmentry, kve_ref_count)) break;
		out[n++] = (Range){e.kve_start, e.kve_end, !!(e.kve_protection & PROT_EXEC), !!(e.kve_protection & PROT_WRITE)};
		at += (size_t)e.kve_structsize;
	}
	free(all);
	return n;
}
int read_mem(int pid, uint64_t at, void *out, size_t n)
{
	memset(out, 0, n);
	return mdbg_copyout(pid, (intptr_t)at, out, n) ? -1 : 0;
}

/* Tried in the way in which its owner takes it, so that free here is free for the owner. */
int port_taken(int port)
{
	struct sockaddr_in sa = {0};
	int one = 1, s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0) return 0;
	sa.sin_family = AF_INET;
	sa.sin_port = htons((uint16_t)port);
	sa.sin_addr.s_addr = htonl(port == REPLAY_PORT ? INADDR_ANY : INADDR_LOOPBACK);
	if (port == REPLAY_PORT) setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
	int taken = bind(s, (struct sockaddr *)&sa, sizeof(sa)) && errno == EADDRINUSE;
	close(s);
	return taken;
}
/* Tried as VI.QSSR claims it: a second VI.QSSR gives up when this is taken. */
int qssr_runs(void)
{
	struct sockaddr_in sa = {0};
	int s = socket(AF_INET, SOCK_DGRAM, 0);
	if (s < 0) return 0;
	sa.sin_family = AF_INET;
	sa.sin_port = htons(47992);
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	int taken = bind(s, (struct sockaddr *)&sa, sizeof(sa)) && errno == EADDRINUSE;
	close(s);
	return taken;
}
long booted(void)
{
	struct timeval at = {0};
	size_t len = sizeof(at);
	int mib[2] = {CTL_KERN, KERN_BOOTTIME};
	return sysctl(mib, 2, &at, &len, NULL, 0) ? 0 : (long)at.tv_sec;
}
int file_locked(const char *path)
{
	int f = open(path, O_RDWR);
	if (f < 0) return 0;
	int locked = flock(f, LOCK_EX | LOCK_NB) && errno == EWOULDBLOCK;
	close(f);
	return locked;
}

void ask_replay_to_stop(void)
{
	static const char ASK[] = "POST /stop HTTP/1.1\r\nHost: 127.0.0.1\r\nX-Mission-Replay: 1\r\n\r\n";
	struct sockaddr_in sa = {0};
	struct timeval limit = {5, 0};
	char said[1024];
	int s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0) return;
	sa.sin_family = AF_INET;
	sa.sin_port = htons(REPLAY_PORT);
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
	setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit));
	if (!connect(s, (struct sockaddr *)&sa, sizeof(sa)) && send(s, ASK, sizeof(ASK) - 1, 0) > 0)
		while (recv(s, said, sizeof(said), 0) > 0) {}
	close(s);
	note("asked GTA Replay to stop");
}

static int gone(int pid)
{
	size_t len;
	if (kill(pid, 0) && errno == ESRCH) return 1;
	uint8_t *all = ask_kernel(KERN_PROC_PID, pid, &len);
	int is = 0;
	if (all && len >= sizeof(struct kinfo_proc)) is = ((const struct kinfo_proc *)all)->ki_stat == SZOMB;
	free(all);
	return is;
}
int stop_proc(int pid)
{
	static const int HOW[] = {SIGTERM, SIGKILL};
	if (pid <= 1 || pid == getpid()) return -1;
	for (int h = 0; h < 2; ++h) {
		if (kill(pid, HOW[h]) && errno != ESRCH) note(strerror(errno));
		for (int i = 0; i < 30; ++i) {
			if (gone(pid)) return 0;
			usleep(100000);
		}
	}
	return -1;
}
