/*
 * Which version of the pack runs.  The file in Payload Manager is the "starter": it runs itself, or hands over to a
 * version that the page has put into VERSIONS.  Payload Manager's own files are never touched, so the starter is always
 * there to fall back on.
 */
#ifndef UPDATE_H
#define UPDATE_H
#include <stddef.h>
#define V_LEN 16
#define PACK_MOST 0x4000000 /* bytes */
typedef struct { char starter[V_LEN], use[V_LEN], before[V_LEN]; } Versions; /* "": none */
extern Versions g_versions;
/* First of all.  1: another version runs now, or this one came too late, so end. */
int update_begin(void);
/* This version is up.  Until it says so, the other one is ready to go on instead. */
void update_ready(void);
/* 1: it follows a version that was open, whose person wants a page and not a start by itself. */
int update_quiet(void);
/* NULL, or why not. */
const char *update_install(const char *file, size_t n, const char *sha256); /* sha256: 64 digits, or "" */
const char *update_back(void);
const char *update_switch(void); /* to the chosen one, now */
void update_tick(void);          /* each second: did the other one come? */
void sha256_hex(const void *data, size_t n, char out[65]);
int start_file(const char *path); /* main.c; 0: handed to the ELF loader */
#endif
