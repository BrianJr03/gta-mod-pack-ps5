> Malice Menu is made by [Bryce4643](https://github.com/Bryce4643/Malice-Menu-and-QoL-Enhancements). This is a changed build for my own use. It has no licence, so it is **not for sharing** and this repository stays private.

# Malice Menu beside Leonida Enhanced (private test build)

For PPSA38500 01.003.001 (PPSA01547 works too). Made from Malice Menu d82dfd8 by Bryce4643 (2026-12-27).

Version 2 ran on a real PS5. Version 3 started there too, but refused a replay while Mission Replay was still running. Version 4, which fixes that, has not been on a PS5 yet. Malice Menu has no licence, so this build is for your own use: please don't share it.

## Order

1. Save the game by hand, then close GTA VI.
2. Load Leonida Enhanced as always (before the game starts).
3. Start GTA VI and go into the world with your save.
4. Leave mission-replay.elf out, also in Autoload: the two change the same story marks. If it is running, Malice switches it off when it loads (version 4). If it has a replay open, finish or cancel that first.
5. Send ps5debug-NG 1.3.5 or newer: https://github.com/Pharaoh2k/ps5debug-NG/releases
6. Send malice-beside-4.elf and go back to the game, not paused. It waits up to two minutes for you, then says "Malice Menu is ready".
7. L3 + Square opens Malice.

## Replaying a mission

Make a manual save first. Quality of Life > Pick a mission to replay > pick one with X. The menu closes and asks; X is yes, Circle is no.
Malice takes you to the marker and puts the story back afterwards. Quality of Life > Stop the replay calls it off before the mission starts.
Only missions you have finished can be replayed. X in the Story Recap stays off: it needs code that Leonida uses.

To get rid of it, close GTA VI. It changes nothing in the game's files. Settings are in /data/malice.

## Grey in this build

These change the game's code, mostly in the places Leonida changes: FOV, no camera shake, the picture options (vignette, dark edges, lens flare,
bloom, depth of field, blur, haze, tint), dead bodies / dismemberment / explosions, prone, smooth steering, Malice Radio,
friendly fire, X in the Story Recap, skip intro logos. Leonida has nearly all of them.

## Use only one of the two for

Weather, time of day, No Clothing. Both menus write the same values there.

## If it stops

The PS5 shows a message with the reason, and /data/malice_loader.log has more. "another mod is in it" means that it saw
something it does not know and changed nothing.

## What was changed

changes.patch has it all, with a test. The loader accepts PPSA38500, never writes game code, asks for memory from a spot that
neither Leonida nor Mission Replay uses, and calls whoever was in the game first. The menu got the list of missions.
Build the menu with `make EXTRA=-DBESIDE`, then `make MaliceBeside.elf` in MaliceLoader.

## Files

- `malice-beside-4.elf`, SHA-256 `010e0ef502ded3067235713166d9e82ed41fb6464a804fcb3775c8a4588c7bab`
- `changes.patch`: goes on top of Malice Menu commit d82dfd8
- `docs/gta6-ps5-notes.md`: what we learned about the game on this console
