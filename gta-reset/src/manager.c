#include "manager.h"
#include "../../gta-mod-pack/src/reset.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#define PORT 9895
#define PAYLOAD_MANAGER 8084

/* The answer's number, with its body in `out`; 0: no answer. */
static int ask(int port, const char *how, const char *path, char *out, size_t cap)
{
	char line[256];
	struct sockaddr_in sa = {0};
	struct timeval limit = {5, 0};
	size_t have = 0;
	int code = 0, s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0) return 0;
	sa.sin_family = AF_INET;
	sa.sin_port = htons((uint16_t)port);
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
	setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit));
	int n = snprintf(line, sizeof(line), "%s %s HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nX-GTA-Mod-Pack: 1\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", how, path, port);
	if (!connect(s, (struct sockaddr *)&sa, sizeof(sa)) && send(s, line, (size_t)n, 0) == n)
		for (ssize_t k; have + 1 < cap && (k = recv(s, out + have, cap - 1 - have, 0)) > 0;) have += (size_t)k;
	close(s);
	out[have] = 0;
	char *body = strstr(out, "\r\n\r\n");
	if (!body || sscanf(out, "HTTP/1.%*d %d", &code) != 1) return 0;
	memmove(out, body + 4, strlen(body + 4) + 1);
	return code;
}

int ask_manager(void)
{
	static char said[0x10000];
	int code = ask(PORT, "POST", "/reset", said, sizeof(said)), silent = 0;
	if (code != 200 && code != 409) {
		note(code ? "the pack's page is older" : "the pack has no page open");
		return NO_MANAGER;
	}
	if (code == 409 && !strstr(said, "being stopped already")) {
		tell(said);
		return 1;
	}
	note("asked GTA 6 Mod Manager to stop the mods; it stays open");
	for (int i = 0; i < 180 && silent < 4; ++i) { /* it tells the person how it went */
		nap(1);
		silent = ask(PORT, "GET", "/state", said, sizeof(said)) == 200 ? 0 : silent + 1;
		if (silent) continue;
		if (strstr(said, "\"phase\":\"idle\"")) return 0;
		if (strstr(said, "\"phase\":\"left\"")) return 1;
	}
	note("GTA 6 Mod Manager does not get on with it");
	return NO_MANAGER;
}

const char *payload_list(void)
{
	static char list[0x40000];
	return ask(PAYLOAD_MANAGER, "GET", "/list_payloads", list, sizeof(list)) == 200 ? list : NULL;
}
