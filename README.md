> Malice Menu is made by [Bryce4643](https://github.com/Bryce4643/Malice-Menu-and-QoL-Enhancements) and has no licence, so this is **not for sharing** and this repository stays private.

# GTA VI, all together (private)

One file, `gta6-all-together.elf`, that starts Leonida Enhanced, VIModLoader, Mission Replay and Malice Menu in the right order. For PPSA38500 01.003.001 on firmware 14.42.

The four ran together on a PS5 on 2026-12-28, started from a computer with `tools/together.py`. The single file holds the same three builds, byte for byte. **The single file itself has not been on a PS5 yet.**

## Set up, once

1. In Payload Manager, have **Leonida Enhanced** and **ps5debug-NG** (1.3.5 or newer) in the list. They are not in this file.
2. In its Autoload tab, take out VIModLoader, Mission Replay and Malice. Leonida may stay.
3. Download `gta6-all-together.elf` from [Releases](../../releases) and add it to Payload Manager.
4. VIModLoader's mods go on the PS5 as before, with `vimod.py`. Kerosene is the one that was tested in this set.

## Each time

1. Save by hand and close GTA VI. Restart the PS5 and jailbreak it, if any of the mods ran since the last restart.
2. Start `gta6-all-together.elf` in Payload Manager.
3. Wait for "Open GTA VI now and load your save".
4. Stay in the world, not paused, until "Malice Menu is ready". That takes about 30 to 60 seconds.

| Menu | Buttons |
|---|---|
| Kerosene (VIModLoader) | R1 + D-pad left |
| Mission Replay | L1 + R3 |
| Malice | L3 + Square |

## If it stops

The PS5 shows a message that starts with "Stopped:" and says what to do. Nothing has been started yet when it is about Payload Manager's list or Autoload, an open game or mods that run already.

| Log | From |
|---|---|
| `/data/gta6-all-together/start.log` | this file: what it started, and when |
| `/data/malice_loader.log` | Malice |
| `/data/mission-replay/replay.log` | Mission Replay |

`python3 tools/together.py --log` fetches the logs of the mods, VIModLoader's too.

## Good to know

- Malice goes in last and in three stages, a few seconds apart. The build that did it all at once crashed the game.
- With several versions of Leonida or ps5debug in the list, the newest name is used.
- It turns on VIModLoader's "datos" setting (`/data/vp_mode`), which this copy of the game needs.
- Grey in this Malice: FOV, camera shake, the picture options, dead bodies, dismemberment, explosions, prone, smooth steering, Malice Radio, friendly fire, X in the Story Recap, skipping the intro logos. Leonida has nearly all of them.
- Use only one mod at a time for weather, time of day, clothing, FOV and vehicles.
- Replay missions with Mission Replay. Malice's own replay has the locked door problem in Coffee Break.

## What is in here

| Folder | Content |
|---|---|
| `all-together/` | source of the single file, its tests, and in `parts/` the three builds in it |
| `source/` | how the three differ from the originals. Malice: `malice-beside-3.patch` on commit d82dfd8, then `malice-beside-8.patch`. Mission Replay: on version 12. VIModLoader (GPL-3.0): 32 bytes of beta 0.35 |
| `tools/` | `together.py`, the same from a computer, one mod more each time. It wants the files of `all-together/parts/` next to it |
| `docs/` | what we learned about the game on this console |

Build: `make PS5_PAYLOAD_SDK=...` in `all-together/`, with ps5-payload-sdk of 2026-12-17 or newer. An older one does not know firmware 14.42.

The version without VIModLoader, malice-beside-3.elf, is in the history: commit c428eff.
