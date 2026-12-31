/* GTA Reset: the same reset as the Reset button of GTA 6 Mod Manager, for when the pack doesn't answer.  The reset itself
 * and the console's side of it are the pack's own files, ../gta-mod-pack/src/reset.c and reset_ps5.c, so the two can't
 * differ. */
#include "../../gta-mod-pack/src/reset.h"
#include "manager.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define VERSION "4"
#define LOG_DIR "/data/gta-mod-pack"
#define LOG_PATH LOG_DIR "/reset.log"
#define LOCK 17447

typedef struct {
	char useless[45];
	char message[3075];
} notify_request_t;
int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

const char ADDED_LIST[] = LOG_DIR "/added.txt";
static const char MARK[] __attribute__((used)) = "GTA Reset " VERSION;
static time_t g_began;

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
	snprintf(request.message, sizeof(request.message), "GTA Reset\n%s", text);
	sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
	note(text);
}
void nap(int seconds) { sleep((unsigned)seconds); }

int main(void)
{
	static char settings[512], on[512];
	signal(SIGPIPE, SIG_IGN);
	signal(SIGHUP, SIG_IGN);
	g_began = time(NULL);
	mkdir(LOG_DIR, 0777);
	struct sockaddr_in sa = {0};
	int lock = socket(AF_INET, SOCK_STREAM, 0);
	sa.sin_family = AF_INET;
	sa.sin_port = htons(LOCK);
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (lock < 0 || bind(lock, (struct sockaddr *)&sa, sizeof(sa)) || listen(lock, 1)) {
		tell("The mods are being stopped already.");
		return 1;
	}
	unlink(LOG_PATH);
	note(MARK);
	int result = ask_manager();
	if (result == NO_MANAGER)
		result = run_reset(BY_GTA_RESET, 1, reset_on(switched_on(LOG_DIR "/settings.txt", settings, sizeof(settings)), payload_list(), on, sizeof(on)));
	close(lock);
	return result;
}
