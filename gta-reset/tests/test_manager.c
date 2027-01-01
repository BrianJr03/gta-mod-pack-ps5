/* manager.c against the pack's page, which ../gta-mod-pack/tests/fake_ps5.c serves. */
#include "../src/manager.h"
#include "../../gta-mod-pack/src/reset.h"
#include <stdio.h>
#include <unistd.h>
void nap(int s) { usleep((unsigned)s * 100000); }
void tell(const char *t) { printf("TELL %s\n", t); }
void note(const char *t) { printf("note %s\n", t); }
int main(void) { printf("= %d\n", ask_manager()); return 0; }
