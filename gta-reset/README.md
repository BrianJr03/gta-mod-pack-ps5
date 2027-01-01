# GTA Reset 5, for GTA 6 Mod Manager PS5

Stops the mods that GTA 6 Mod Manager (called GTA Mod Pack up to 3.24) leaves running, so that you can start it again without restarting the PS5.

GTA 6 Mod Manager has the same reset built in (its Reset button), from the same files: this one is for when the manager hangs or can't be started. Version 5 is built from the same reset as GTA 6 Mod Manager with "Stop the mods when GTA VI closes" and works as version 4. Version 4 also closes GTA Sliders, and ViceTuner and Leonida Enhanced when they are switched on in GTA 6 Mod Manager, so that nothing builds up over many rounds and the next Start loads them fresh. Not yet tested on a PS5. **Version 2 was confirmed on a PS5 on 2026-12-30** with GTA Mod Pack 3.19 (PPSA38500, 01.003.001, firmware 14.42). Make a manual save first.

1. Save and close GTA VI completely.
2. Start `GTA Reset.elf` in Payload Manager and wait for "Done" (about 10 to 60 seconds).
3. Press Start on the page of GTA 6 Mod Manager, and open GTA VI when it says so. If the page is not open, start `GTA6 MM.elf`.

When the page of GTA 6 Mod Manager (GTA Mod Pack 3.19 or newer) is open, it asks the pack to stop the mods and leaves the pack and its page open. The pack then does the same as its Reset button. Versions of the pack that are older than this change leave ViceTuner and Leonida running then. Otherwise GTA Reset stops them by itself:

It stops GTA 6 Mod Manager, VIModLoader, GTA Replay and its menu, Malice, GTA Shortcuts and GTA Sliders, and the mods that the pack started for you (`/data/gta-mod-pack/added.txt`). It also stops ViceTuner and Leonida Enhanced when they are switched on in the pack's settings (`/data/gta-mod-pack/settings.txt`, or all of them without settings) and in Payload Manager's list. It does nothing while GTA VI is open.

It leaves these running: ps5debug-NG, which lives inside the system's SceShellCore and refuses to start a second time anyway, ViceTuner and Leonida when they are switched off in the pack, VI.QSSR, which waits for every new run of GTA VI by itself and is to be started only once per PS5 session, and everything that is not in the pack, such as the jailbreak (kstuff, the ELF loader, Payload Manager, nanoDNS, ShadowMountPlus, FTP).

Why it is needed: Malice goes into the game once and ends when the game closes. The others stay and wait for the next game, and the pack refuses to start while they run, so nothing loads Malice again.

Log: `/data/gta-mod-pack/reset.log`. If it says that something is still running, restart the PS5 that time. If ViceTuner or Leonida could not be closed, it says so, and the pack goes on with the one that still runs.

Build: `make PS5_PAYLOAD_SDK=...` with ps5-payload-sdk of 2026-12-17 or newer, here in `gta-reset/`. It builds `../gta-mod-pack/src/reset.c` and `reset_ps5.c`, the pack's own reset, and puts their SHA-256 into the ELF. Tests: `gta-mod-pack/tests/docker.sh` (`test_reset` for the reset, `test_sources` for the file at the root).

**When the shared reset changes:** give GTA Reset a new version (`VERSION` in `src/main.c`, and a line in `versions.txt`), rebuild it, copy `gta-reset.elf` to `GTA Reset.elf` at the root, commit it, then point `gta-reset.json` at that commit. `test_sources` fails until all of that is done.
