# GTA Mod Pack PS5

**Five GTA VI mods for a jailbroken PS5, started in the right order by one file: [`GTA Mod Pack.elf`](GTA%20Mod%20Pack.elf).**
For PPSA38500 01.003.001 on firmware 14.42.

## Mods included

| Mod | What it adds | Open it with | Made by |
|---|---|---|---|
| **Leonida Enhanced** * | Higher frame rate, weather and rain fixes, own-music radio, camera and picture options | the **LEONIDA** tab in the game's settings | [lowbit](https://github.com/lowbit/leonida-enhanced-edition) |
| **VIModLoader** | Loads mods such as **Kerosene**, **SuperGTA**, **VI Emotes** and **Homestead** | see [Status](#status) | [flashierpeak](https://github.com/flashierpeak/VIModLoader), Kerosene by [ACDevkit](https://github.com/ACDevkit/Kerosene) |
| **GTA Replay** | Plays finished story missions again | **L1 + R3**, can be changed in its menu | BrianJr03, with menu code from [OpenLeonidaMenu](https://github.com/jamesst20/OpenLeonidaMenu) |
| **Malice Menu** | Mod menu | **L3 + Square** | [Bryce4643](https://github.com/Bryce4643/Malice-Menu-and-QoL-Enhancements) |
| **GTA Shortcuts** | Shows every mod's buttons on the weapon wheel, and draws the menu of GTA Sliders (a separate file) | hold **L1**; GTA Sliders: **R1 + D-pad down** | BrianJr03, with code from [OpenLeonidaMenu](https://github.com/jamesst20/OpenLeonidaMenu) |

\* The pack starts Leonida Enhanced and ps5debug-NG from Payload Manager's list, so both have to be there. The other four are in the file. Kerosene and other VIModLoader mods are installed on the PS5 separately.

> Malice Menu is made by [Bryce4643](https://github.com/Bryce4643/Malice-Menu-and-QoL-Enhancements) and is included with the author's permission. It has no open licence, so ask Bryce4643 before you share it or build on it. The licences of all parts are in [LICENSES.md](LICENSES.md).

> For your own console and your own copy of the game, in single player. Back up your saves first.

## Status

**Pack 3.3 has not been on a PS5 yet.** It is pack 3.2 with GTA Shortcuts 1.4.0, whose list shows the buttons that you set in your mods. [Pack 3.2](https://github.com/BrianJr03/gta-mod-pack-ps5/releases/tag/v3.2) ran on a PS5 on 2026-12-29 with all five mods, beside GTA Sliders 6 and its menu.

Up to pack 2, GTA Replay was sometimes too early with many VIModLoader mods and refused, and then Malice and GTA Shortcuts were not started. Since pack 3 it waits for VIModLoader, and no mod holds back the next. That was a matter of timing, so it takes more runs to be sure.

These VIModLoader mods worked in the pack at the same time (pack 2):

| VIModLoader mod | Open it with | In the pack |
|---|---|---|
| **Kerosene** | R1 + D-pad left | Works |
| **SuperGTA** (needs VISE) | R1 + D-pad up | Works |
| **VI Emotes** (needs VISE) | hold D-pad left | Works |
| **Homestead** | hold touchpad + Options | Works |
| Fight Club VI, Real Vehicles Pack | | Not tested in the pack |

Versions: VIModLoader beta 0.35, GTA Replay 16, Malice on commit d82dfd8, GTA Shortcuts 1.4.0.

GTA Replay was called Mission Replay and GTA Shortcuts was called Mod Shortcuts. Their folders on the PS5 keep the old names, so that settings and your list stay.

## Set up, once

1. In Payload Manager, have **Leonida Enhanced** and **ps5debug-NG** (1.3.5 or newer) in the list. They are not in this file.
2. In its Autoload tab, take out VIModLoader, Mission Replay, Malice and Mod Shortcuts. Leonida may stay.
3. Download [`GTA Mod Pack.elf`](GTA%20Mod%20Pack.elf) and add it to Payload Manager.
4. VIModLoader's mods go on the PS5 as before, with `vimod.py`. See [Status](#status) for the ones that were tested in the pack.

## Each time

1. Save by hand and close GTA VI. Restart the PS5 and jailbreak it, if any of the mods ran since the last restart.
2. Start `GTA Mod Pack.elf` in Payload Manager.
3. Wait for "Open GTA VI now and load your save".
4. Stay in the world, not paused, until "Malice Menu is ready". That takes about 30 to 60 seconds, longer with many VIModLoader mods. You can play from then on.
5. About 45 seconds of play later GTA Shortcuts says "Ready". It waits while the game is paused.

## Add or update VIModLoader's mods

The pack uses whatever [`vimod.py`](tools/vimod.py) installs, because both use the same mods folder on the PS5 (`/data/GTAVI-MODS`). By default the script installs the versions that VIModLoader's author tested, not the newest.

| Command | What it does |
|---|---|
| `python3 vimod.py --check` | Lists newer versions. Installs nothing |
| `python3 vimod.py --mods supergta --newest` | Updates one mod to its newest version |
| `python3 vimod.py --mods supergta` | Puts the tested version back |

1. Back up your saves and close GTA VI.
2. Run the command. The names are `kerosene`, `supergta`, `emotes`, `homestead`, `fightclub`, `realcars` and `vise`. `supergta` and `emotes` bring VISE along in the same way.
3. Restart the PS5, jailbreak it and start the pack as usual. Don't use the script's `--start`: the pack has its own VIModLoader.

The script adds and replaces files but deletes none. If VIModLoader's page then lists a mod twice, or a mod acts up after a change of version, delete that mod on the page and install it again.

Update one mod at a time. The set in [Status](#status) worked with the tested versions.

**Not updated by the script:** Leonida, which has its own releases, and what is built into the pack: VIModLoader, GTA Replay, Malice and GTA Shortcuts. Those need a new build of the pack.

## If it stops

The PS5 shows a message that starts with "Stopped:" and says what to do. Nothing has been started yet when it is about Payload Manager's list or Autoload, an open game or mods that run already.

| Log | From |
|---|---|
| `/data/gta-mod-pack/start.log` | this file: what it started, and when |
| `/data/malice_loader.log` | Malice |
| `/data/mission-replay/replay.log` | GTA Replay |
| `/data/mod-shortcuts/loader.log` | GTA Shortcuts |

`python3 tools/together.py --log` fetches all of these and VIModLoader's.

A mod that does not go in never holds back the ones after it. At the end a message says which ones are missing: "Not loaded this time: ...". Malice gets up to four goes when the save is not loaded yet or the game is paused, and GTA Shortcuts always goes in last.

GTA Replay waits for VIModLoader up to three minutes, and up to one minute when VIModLoader does nothing, for example with all its mods off.

## Good to know

- Malice goes in after the first three and in three stages, a few seconds apart. The build that did it all at once crashed the game.
- With several versions of Leonida or ps5debug in the list, the newest name is used.
- It turns on VIModLoader's "datos" setting (`/data/vp_mode`), which this copy of the game needs.
- Grey in this Malice: FOV, camera shake, the picture options, dead bodies, dismemberment, explosions, prone, smooth steering, Malice Radio, friendly fire, X in the Story Recap, skipping the intro logos. Leonida has nearly all of them.
- Use only one mod at a time for weather, time of day, clothing, FOV and vehicles.
- The list of GTA Shortcuts is `/data/mod-shortcuts/shortcuts.txt`; edit it over FTP.
- Replay missions with GTA Replay. Malice's own replay has the locked door problem in Coffee Break.

## What is in here

| Folder | Content |
|---|---|
| `gta-mod-pack/` | source of the single file, its tests, and in `parts/` the four builds in it |
| `source/` | how they differ from the originals. Malice: `malice-beside-3.patch` on commit d82dfd8, then `malice-beside-8.patch`. GTA Replay: `mission-replay-16.patch` on version 12 of Mission Replay. GTA Shortcuts (GPL-3.0): its whole source. VIModLoader (GPL-3.0): 32 bytes of beta 0.35 |
| `tools/` | `together.py`, the same from a computer, one mod more each time. It wants the files of `gta-mod-pack/parts/` next to it |
| `licenses/` | notices of what the mods contain, see [LICENSES.md](LICENSES.md) |
| `docs/` | what we learned about the game on this console |

Build: `make PS5_PAYLOAD_SDK=...` in `gta-mod-pack/` makes `gta-mod-pack.elf`, which is `GTA Mod Pack.elf` here. It needs ps5-payload-sdk of 2026-12-17 or newer. An older one does not know firmware 14.42.

The version without VIModLoader, malice-beside-3.elf, is in the history: commit c428eff.
