/* GTA 6 Mod Manager (GTA Mod Pack up to 3.24) 3.19 and newer has a page that stays open.  It can stop the mods itself, so it is asked to. */
#ifndef MANAGER_H
#define MANAGER_H
enum { NO_MANAGER = -1 };
const char *payload_list(void); /* Payload Manager's list of payloads; NULL: no answer */
int ask_manager(void); /* 0: the mods are stopped; 1: not, and it was told why; NO_MANAGER: do it here */
#endif
