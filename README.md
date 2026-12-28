> Malice Menu is made by [Bryce4643](https://github.com/Bryce4643/Malice-Menu-and-QoL-Enhancements). This is a changed build for my own use. It has no licence, so it is **not for sharing** and this repository stays private.

# Malice Menu beside Leonida Enhanced (private test build)

For PPSA38500 01.003.001 (PPSA01547 works too). Made from Malice Menu d82dfd8 by Bryce4643 (2026-12-27).

Versions 2 and 3 ran on a real PS5. Version 3 is the one in use: missions are replayed with Mission Replay, because Malice's own replay has the locked door problem in Coffee Break. Version 4 switched Mission Replay off and was dropped. Malice Menu has no licence, so this build is for your own use: please don't share it.

## Order

1. Save the game by hand, then close GTA VI.
2. Load Leonida Enhanced as always (before the game starts).
3. Start GTA VI and go into the world with your save.
4. Send mission-replay.elf and wait for its message. It has to be in the game before Malice.
5. Send ps5debug-NG 1.3.5 or newer: https://github.com/Pharaoh2k/ps5debug-NG/releases
6. Send malice-beside-3.elf and go back to the game, not paused. It waits up to two minutes for you, then says "Malice Menu is ready".
7. L3 + Square opens Malice.

## Replaying a mission

Use Mission Replay. Malice's own list, below, only works while Mission Replay is not in the game.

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

- `malice-beside-3.elf`, SHA-256 `1bacf0fe46067b1ae9b93aafcc5f3bef636cc6f43fc08f5bba45bd1efee88eda`
- `changes.patch`: goes on top of Malice Menu commit d82dfd8
- `docs/gta6-ps5-notes.md`: what we learned about the game on this console
