#include "update.h"
#include "order.h"
#include "panel.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define DIR LOG_DIR "/versions"
#define CHOICE LOG_DIR "/version.txt"
#define HANDOVER LOG_DIR "/handover.txt" /* "version time how": there while the version named in it has not come up */
#define FRESH 90
#ifndef PATIENCE
#define PATIENCE 30 /* seconds for the other one to come up */
#endif
#define MARK "GTA-MOD-PACK-VERSION="
/* Found in the file, so that nothing else is taken for the pack.  3.20 and older have none, and no page to come back with. */
__attribute__((used)) static const char g_mark[] = MARK VERSION;

Versions g_versions;
static int g_quiet;
static time_t g_switched;

/* ---- SHA-256 */

static uint32_t turn(uint32_t x, int n) { return x >> n | x << (32 - n); }
static void sha_block(uint32_t *h, const uint8_t *p)
{
	static const uint32_t K[64] = {
	    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
	    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
	    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
	    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
	uint32_t w[64], v[8];
	for (int i = 0; i < 16; ++i) w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
	for (int i = 16; i < 64; ++i)
		w[i] = w[i - 16] + w[i - 7] + (turn(w[i - 15], 7) ^ turn(w[i - 15], 18) ^ w[i - 15] >> 3) + (turn(w[i - 2], 17) ^ turn(w[i - 2], 19) ^ w[i - 2] >> 10);
	memcpy(v, h, sizeof(v));
	for (int i = 0; i < 64; ++i) {
		uint32_t a = v[7] + (turn(v[4], 6) ^ turn(v[4], 11) ^ turn(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i];
		uint32_t b = (turn(v[0], 2) ^ turn(v[0], 13) ^ turn(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
		memmove(v + 1, v, 7 * sizeof(*v));
		v[4] += a;
		v[0] = a + b;
	}
	for (int i = 0; i < 8; ++i) h[i] += v[i];
}
void sha256_hex(const void *data, size_t n, char out[65])
{
	uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
	uint8_t end[128] = {0};
	const uint8_t *p = data;
	size_t left = n;
	for (; left >= 64; left -= 64, p += 64) sha_block(h, p);
	if (left) memcpy(end, p, left);
	end[left] = 0x80;
	size_t last = left < 56 ? 64 : 128;
	for (int i = 0; i < 8; ++i) end[last - 1 - (size_t)i] = (uint8_t)((uint64_t)n * 8 >> (8 * i));
	for (size_t i = 0; i < last; i += 64) sha_block(h, end + i);
	for (int i = 0; i < 8; ++i) snprintf(out + i * 8, 9, "%08x", (unsigned)h[i]);
}

/* ---- files */

/* Digits and dots only: it becomes a file's name. */
static int version_ok(const char *v) { return v[0] >= '0' && v[0] <= '9' && strlen(v) < V_LEN && strspn(v, "0123456789.") == strlen(v) && !strstr(v, ".."); }
static const char *path_of(const char *v, char out[256])
{
	snprintf(out, 256, DIR "/%s.elf", v);
	return out;
}
static int have(const char *v)
{
	struct stat s;
	char path[256];
	return version_ok(v) && !stat(path_of(v, path), &s) && s.st_size > 0;
}
/* Written whole and then put in place, so that it is never half. */
static int write_whole(const char *path, const void *data, size_t n)
{
	char fresh[300];
	snprintf(fresh, sizeof(fresh), "%s.new", path);
	FILE *f = fopen(fresh, "wb");
	if (!f) return -1;
	int bad = fwrite(data, 1, n, f) != n || fflush(f) || fsync(fileno(f));
	if (!fclose(f) && !bad && !rename(fresh, path)) return 0;
	unlink(fresh);
	return -1;
}
static int save(const Versions *v)
{
	char text[128];
	int n = snprintf(text, sizeof(text), "starter=%s\nuse=%s\nbefore=%s\n", v->starter, v->use, v->before);
	if (write_whole(CHOICE, text, (size_t)n)) return -1;
	g_versions = *v;
	return 0;
}
static void load(void)
{
	char line[128];
	memset(&g_versions, 0, sizeof(g_versions));
	FILE *f = fopen(CHOICE, "r");
	if (!f) return;
	while (fgets(line, sizeof(line), f)) {
		line[strcspn(line, "\r\n")] = 0;
		char *v = strchr(line, '=');
		if (!v || !version_ok(v + 1)) continue;
		*v++ = 0;
		char *to = !strcmp(line, "starter") ? g_versions.starter : !strcmp(line, "use") ? g_versions.use : !strcmp(line, "before") ? g_versions.before : NULL;
		if (to) snprintf(to, V_LEN, "%s", v);
	}
	fclose(f);
}
/* What neither runs, nor is chosen, nor is there to go back to. */
static void drop(const char *v)
{
	char path[256];
	if (version_ok(v) && strcmp(v, VERSION) && strcmp(v, g_versions.use) && strcmp(v, g_versions.before)) unlink(path_of(v, path));
}

/* ---- from one version to the other */

/* `how`: "start", "switch" (from the page), or "late" (nobody waits for it any more). */
static int handover(const char *version, const char *how)
{
	char text[64];
	int n = snprintf(text, sizeof(text), "%s %lld %s\n", version, (long long)time(NULL), how);
	return write_whole(HANDOVER, text, (size_t)n);
}
/* Its age in seconds; -1: there is none. */
static long long read_handover(char version[V_LEN], char how[8])
{
	long long then = 0;
	FILE *f = fopen(HANDOVER, "r");
	version[0] = how[0] = 0;
	if (!f) return -1;
	int ok = fscanf(f, "%15s %lld %7s", version, &then, how) == 3;
	fclose(f);
	then = (long long)time(NULL) - then;
	return !ok ? -1 : then < 0 ? FRESH : then;
}
static int waiting(void)
{
	struct stat s;
	return !stat(HANDOVER, &s);
}
/* `version` did not come up: this one is used from now on, and that one can be tried again on the page. */
static void gave_up_on(const char *which)
{
	char line[200], version[V_LEN];
	snprintf(version, sizeof(version), "%s", which); /* it may stand in g_versions */
	Versions v = g_versions;
	snprintf(v.before, V_LEN, "%s", have(version) ? version : "");
	snprintf(v.use, V_LEN, "%s", VERSION);
	save(&v);
	snprintf(line, sizeof(line), "Version %s did not start, so you are on " VERSION ".", version);
	tell(line);
}

int update_begin(void)
{
	char version[V_LEN], how[8], path[256];
	long long age = read_handover(version, how);
	load();
	int had_turn = !strcmp(version, g_versions.use);
	mkdir(DIR, 0777);
	if (age >= 0 && age < FRESH && !strcmp(version, VERSION)) { /* it is this one's turn */
		if (strcmp(how, "late")) {
			g_quiet = !strcmp(how, "switch");
			return 0;
		}
		unlink(HANDOVER);
		return 1;
	}
	/* So this is the file from Payload Manager. */
	if (age >= 0 && age < PATIENCE + 2 && !strcmp(how, "start")) return 1; /* started twice: the first one sees to it */
	unlink(HANDOVER);
	if (strcmp(g_versions.starter, VERSION)) { /* put there by hand, which counts more than an older choice */
		Versions v = {VERSION, VERSION, ""};
		if (strcmp(g_versions.use, VERSION) && have(g_versions.use)) snprintf(v.before, V_LEN, "%s", g_versions.use);
		save(&v);
		return 0;
	}
	if (!strcmp(g_versions.use, VERSION)) return 0;
	if (!have(g_versions.use)) {
		Versions v = {VERSION, VERSION, ""};
		save(&v);
		return 0;
	}
	snprintf(version, V_LEN, "%s", g_versions.use);
	if (age >= 0 && strcmp(how, "late") && had_turn) { /* it had its turn, and never came up */
		gave_up_on(version);
		return 0;
	}
	if (!handover(version, "start") && !start_file(path_of(version, path)))
		for (int i = 0; i < PATIENCE * 4; ++i) {
			if (!waiting()) return 1;
			usleep(250000);
		}
	handover(version, "late"); /* if it still comes, it ends at once */
	gave_up_on(version);
	return 0;
}
void update_ready(void)
{
	unlink(HANDOVER);
	if (g_versions.use[0]) return; /* it could not be written */
	snprintf(g_versions.use, V_LEN, "%s", VERSION);
	snprintf(g_versions.starter, V_LEN, "%s", VERSION);
}
int update_quiet(void) { return g_quiet; }

/* The version that stands in the file. */
static int version_in(const char *file, size_t n, char out[V_LEN])
{
	const size_t len = sizeof(MARK) - 1;
	for (const char *p = file, *end = file + n; (size_t)(end - p) > len + V_LEN && (p = memchr(p, MARK[0], (size_t)(end - p) - len - V_LEN)); ++p) {
		if (memcmp(p, MARK, len) || !memchr(p + len, 0, V_LEN) || !version_ok(p + len)) continue;
		snprintf(out, V_LEN, "%s", p + len);
		return 0;
	}
	return -1;
}
const char *update_install(const char *file, size_t n, const char *sha256)
{
	char sum[65], version[V_LEN], path[256], old[2][V_LEN];
	Versions v = g_versions;
	if (g_switched) return "The other version is being started already.";
	sha256_hex(file, n, sum);
	if (*sha256 && strcasecmp(sum, sha256)) return "The file did not arrive whole. Nothing was changed. Try again.";
	if (n < 64 || memcmp(file, "\177ELF", 4) || version_in(file, n, version)) return "This is not a file of GTA 6 Mod Manager 3.21 or newer. Nothing was changed.";
	if (!strcmp(version, VERSION)) return "This is the version that you have already.";
	if (write_whole(path_of(version, path), file, n)) return "The file could not be saved. Is there space left on the PS5? Nothing was changed.";
	memcpy(old[0], v.use, V_LEN);
	memcpy(old[1], v.before, V_LEN);
	/* the starter has no file here, and needs none */
	snprintf(v.before, V_LEN, "%s", VERSION);
	snprintf(v.use, V_LEN, "%s", version);
	if (save(&v)) return "The choice could not be saved. Nothing was changed.";
	drop(old[0]);
	drop(old[1]);
	snprintf(path, sizeof(path), "installed %s, %zu bytes, sha256 %s", version, n, sum);
	note(path);
	return NULL;
}
const char *update_back(void)
{
	Versions v = g_versions;
	if (g_switched) return "The other version is being started already.";
	if (!v.before[0] || (strcmp(v.before, v.starter) && strcmp(v.before, VERSION) && !have(v.before))) return "There is no other version to go to.";
	memcpy(v.use, g_versions.before, V_LEN);
	memcpy(v.before, g_versions.use, V_LEN);
	return save(&v) ? "The choice could not be saved. Nothing was changed." : NULL;
}
const char *update_switch(void)
{
	char path[256];
	if (g_switched) return "The other version is being started already.";
	if (!strcmp(g_versions.use, VERSION)) return "This version runs already.";
	if (!have(g_versions.use)) return "Start GTA 6 Mod Manager again in Payload Manager to change to it.";
	if (handover(g_versions.use, "switch")) return "The choice could not be saved. Try again.";
	if (start_file(path_of(g_versions.use, path))) {
		unlink(HANDOVER);
		return "The PS5's ELF loader does not answer. Start GTA 6 Mod Manager again in Payload Manager.";
	}
	g_switched = time(NULL);
	return NULL;
}
/* When the other one comes up, it ends this one before it says that it is ready. */
void update_tick(void)
{
	if (!g_switched) return;
	if (!waiting()) g_switched = 0;
	else if (time(NULL) - g_switched >= PATIENCE) {
		g_switched = 0;
		handover(g_versions.use, "late");
		gave_up_on(g_versions.use);
	}
}
