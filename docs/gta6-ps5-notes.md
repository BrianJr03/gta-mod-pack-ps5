# What we learned: GTA VI 01.003.001 on PS5

Working notes from building Mission Replay on one console: **PPSA38500, 01.003.001, backup copy, firmware 14.42**.
Each point says how sure it is. **Seen** = seen on that console. **Source** = read in other projects' code or docs. **Untested** = neither.

## The copy and the version

- PPSA38500 is the AU/NZ copy. Leonida Enhanced was tested on it, and on PPSA01547 in a shorter test (Source).
- OpenLeonidaMenu's docs say that PPSA01547 and PPSA38500 have **identical code in 01.003.001** and use one address file for both (Source: `base/docs/OFFSETS.md`). Data can still differ: Leonida says the AU/NZ copy hides three items.
- 30 native addresses in OpenLeonidaMenu's file for both copies are also in Malice's headers for PPSA01547, with the same value (checked by script).
- The code of this backup copy can be **read** with `mdbg_copyout` (Seen). Store copies on firmware 14.xx have it locked; it reads as zeros and must not be touched, not even through physical memory (Source).

## Addresses

- The eboot is loaded at another base in every run. Get it with `kernel_dynlib_handle(pid, "eboot.bin")` and `kernel_dynlib_mapbase_addr` (Seen).
- All offsets below are from that base. OpenLeonidaMenu adds 0x400000 to them in its files. Malice uses them as they are, like we do.

| What | Offset | State |
|---|---|---|
| Script slot: vtable entry that runs one script for a frame | 0xA30CB90, holds 0x6D0F2D0 | Seen, we hook it |
| Player's character (pointer) | 0xDBF8000 | Seen |
| Native PLAYER_PED_ID | 0x6B98EB0 | Seen |
| Script lock, and the function that takes it | 0xE5D3610, 0x1040 | Seen |
| Native that moves a character | 0x6A8B640 | Seen |
| Create a vehicle | 0x6CF8D50 | Source |
| Position in an entity, its 32 m square | +0x70, +0x7C | Seen |
| Free bytes after the code, used by us | 0x8ECB880 to 0x8ECBE40 | Seen |
| Free bytes after the data, used by us | 0xE6E2B00 to 0xE6E2CC0 | Seen |
| Same area, used by Leonida Enhanced | from 0xE6E2CC0 | Source |
| Same area, used by the normal Malice loader for a moment | 0x200 bytes at 0xE6E2000, 0xE6E2800 or 0xE6E3000 | Source |

## Firmware 14.42

- ps5-payload-sdk has to be from **2026-12-17 or later** (Seen: ours works).
- `mdbg_copyout` reads the game. `mdbg_copyin` does not write it any more. We write through the page tables and the kernel's direct map (`ps5/kmem.c`), at most 1 KB per copy: one 57 KB copy never came back (Source: gta6-mission-replay).
- `sceKernelGetAppInfo` holds the title id. Search the first 0x80 bytes for it, because its place changed between firmwares.
- Payload Manager answers on port 8084 and gives ELFs to the loader on 127.0.0.1:9021. A payload can start another ELF the same way (Source; our use of it is Untested).
- Malice needs **ps5debug-NG on port 744**. Its README asks for 1.3.5 or newer with a *store* copy on 14.xx, because older ones can reboot the console (Source).

## Natives

- A handler takes one pointer: `{u64 *args, void *result, i32 count, u32 data_count, u8 data[0x30]}`. A character or vehicle takes two argument slots.
- Call them only from the game's script thread. From another thread the game crashes.
- Before use we compare the first bytes of a function with what we expect, and refuse when they differ.

## Which mods go together

- **Mission Replay and Leonida Enhanced:** made to run together. Leonida goes first, before the game starts.
- **Mission Replay and the normal Malice Menu:** not together. Both replace the same script slot and each expects the game's own function there.
- **The normal Malice Menu and Leonida:** not together. They change more than 25 of the same places in the game's code.
- **The Malice build "beside" (malice-beside) and Leonida:** together (Seen, version 2). It goes in through data alone, like Malice does for store copies, takes its moment of memory at 0xE6E3BF0 (0x100 bytes; from pack 3.25.1 at 0xE6E3280 when the first is taken, as VI.QSSR 0.2.7 does), and calls what was in the slots before.
- **All three:** Mission Replay has to be in before the Malice build (Untested on the console, ok in the simulated game). Only one of them may replay missions, as both change the same marks.
- **Replay in the Malice build:** the replay itself needs only data and natives. Only its button in the Story Recap needs the text lookup at 0x1E19C40, which Leonida also hooks. So it has a list in the menu instead (Untested on the console, ok in the simulated game).
- **Malice's check that the game runs:** it looks at the game's clock at 0xDC08A38 for two seconds. Its first try on the console said the game was not running. Looking at the game's milliseconds at 0xE6B5D30 too, and waiting for up to two minutes, fixed it.
- **OpenLeonidaMenu forks and Leonida:** together, by Leonida's README.
- Leonida's buttons: R3 with D-pad Right, Left and Up. Malice's menu: L3 + Square. Ours: L1 + R3.

## Doors, for replays

A door has up to 14 layers of locks (story, map, script). Each layer has a mask and a value. Clearing the story's layers is not enough in some rooms. What worked in the locked motel room was moving the player 2 m ahead with the native above.

## How we work

- Look first, write second. Every address is checked before the first write, and a mismatch stops the program.
- Everything is tested against a made-up game on the computer first, and gives a log that can be read afterwards.
- Make a manual save in a separate slot before each new test.
