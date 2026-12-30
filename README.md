# GTA Mod Pack PS5

**Run your GTA VI mods together on a jailbroken PS5, from one file.**

Start [`GTA Mod Pack.elf`](GTA%20Mod%20Pack.elf), open the game when it tells you to, and load your save. The pack starts up to seven mods in the order that lets them work side by side, waits for each one, and tells you if one didn't load.

- **Replay missions** you finished, with strangers and side jobs, and keep your favorites.
- **Change Lucia's and Jason's bodies** with sliders and presets.
- **Use a mod menu**, and load mods such as Kerosene, SuperGTA, VI Emotes, Homestead, Fight Club VI and the Real Vehicles Pack.
- **Raise the frame rate** and change the picture, camera and weather.
- **See every mod's buttons** by holding L1.
- **Play again without restarting the PS5**, with [GTA Reset](#gta-reset-play-again-without-restarting-the-ps5).

| Works with | |
|---|---|
| Game | GTA VI **PPSA38500**, version **01.003.001** only |
| Console | Jailbroken PS5 with Payload Manager. Tested on firmware 14.42 |

**[Set it up](#set-up-once)** · **[Start it each time](#each-time)** · **[GTA Reset](#gta-reset-play-again-without-restarting-the-ps5)** · **[If it stops](#if-it-stops)** · **[Releases](https://github.com/BrianJr03/gta-mod-pack-ps5/releases)**

> For your own console and your own copy of the game, in single player. Back up your saves first.

## Built in

| Mod | What it adds | Open it with | Made by |
|---|---|---|---|
| **GTA Replay** | Plays finished story missions, strangers and side jobs again, with favorites. Can start unfinished ones early, after a warning. Sets a waypoint to a random event | **L1 + R3**, can be changed in its menu, or its web page, port 9896 | [BrianJr03](https://github.com/BrianJr03/gta6-mission-replay-ps5), built on [gta6-mission-replay](https://github.com/PhialsBasement/gta6-mission-replay) by PhialsBasement, with menu code from [OpenLeonidaMenu](https://github.com/jamesst20/OpenLeonidaMenu) |
| **GTA Sliders** | Body sliders and presets for Lucia and Jason | its web page, port 9897. **R1 + D-pad down** once "Menu in the game" is on there | [BrianJr03](https://github.com/BrianJr03/gta-sliders), with sliders and presets from [Kerosene](https://github.com/ACDevkit/Kerosene) and the [Modmee Character Editor](https://github.com/Modmee/modmee-character-editor) |
| **GTA Shortcuts** | Shows every mod's buttons and web page on the weapon wheel, and draws the menu of GTA Sliders | hold **L1** | [BrianJr03](https://github.com/BrianJr03/gta-shortcuts), with code from [OpenLeonidaMenu](https://github.com/jamesst20/OpenLeonidaMenu) |
| **Malice Menu** | Mod menu | **L3 + Square** | [Bryce4643](https://github.com/Bryce4643/Malice-Menu-and-QoL-Enhancements) |
| **VIModLoader** | Loads mods such as **Kerosene**, **SuperGTA**, **VI Emotes** and **Homestead** | see [Status](#status) | [flashierpeak](https://github.com/flashierpeak/VIModLoader), Kerosene by [ACDevkit](https://github.com/ACDevkit/Kerosene) |

Kerosene and the other mods that VIModLoader loads are [installed on the PS5 separately](#add-or-update-vimodloaders-mods).

## Started from Payload Manager's list

These are not in the file. Add them to Payload Manager yourself, and the pack starts them at the right moment.

| Mod | What it adds | Open it with | Made by |
|---|---|---|---|
| **Leonida Enhanced** | Higher frame rate, weather and rain fixes, own-music radio, camera and picture options | the **LEONIDA** tab in the game's settings | [lowbit](https://github.com/lowbit/leonida-enhanced-edition) |
| **ViceTuner** (optional) | Unlocks the frame rate, frame generation, VRR | its web page, port 6160 | [HSgod](https://github.com/HSgod/ViceTuner) |
| **ps5debug-NG** | Nothing in the game. Malice Menu needs it to load | | OSR and Pharaoh2k |

Leonida Enhanced and ps5debug-NG have to be there. Without ViceTuner the pack goes on.

> Malice Menu is made by [Bryce4643](https://github.com/Bryce4643/Malice-Menu-and-QoL-Enhancements) and is included with the author's permission. It has no open licence, so ask Bryce4643 before you share it or build on it. The licences of all parts are in [LICENSES.md](LICENSES.md).

## Status

**Tested: pack 3.14 ran on a PS5 on 2026-12-30** (PPSA38500, 01.003.001, firmware 14.42). The pack here is 3.15, which only changes the banner of GTA Replay's menu. [GTA Reset](#gta-reset-play-again-without-restarting-the-ps5) worked there too.

These VIModLoader mods work with the pack on a PS5. The first four were also tested all at the same time:

| VIModLoader mod | Open it with | In the pack |
|---|---|---|
| **Kerosene** | R1 + D-pad left | Works |
| **SuperGTA** (needs VISE) | R1 + D-pad up | Works |
| **VI Emotes** (needs VISE) | hold D-pad left | Works |
| **Homestead** | hold touchpad + Options | Works |
| **Fight Club VI** | after 10 PM, go to one of its places on the map and talk to Abel | Works |
| **Real Vehicles Pack** | replaces the game's cars by itself | Works |

Versions: VIModLoader beta 0.35, GTA Replay 26, Malice on commit d82dfd8, GTA Shortcuts 1.5.0, GTA Sliders 8.

GTA Replay was called Mission Replay, GTA Shortcuts was called Mod Shortcuts and GTA Sliders was called Body Sliders. Their folders on the PS5 keep the old names, so that your settings, favorites, presets and list stay.

## Set up, once

1. In Payload Manager, have **Leonida Enhanced** and **ps5debug-NG** (1.3.5 or newer) in the list, and **ViceTuner** if you want it. They are not in this file.
2. In its Autoload tab, take out VIModLoader, Mission Replay, Malice and Mod Shortcuts. Leonida and ViceTuner may stay.
3. Download [`GTA Mod Pack.elf`](GTA%20Mod%20Pack.elf) and add it to Payload Manager.
4. VIModLoader's mods go on the PS5 as before, with `vimod.py`. See [Status](#status) for the ones that were tested in the pack.

## Each time

1. Save by hand and close GTA VI. If any of the mods ran since the last restart, [start GTA Reset](#gta-reset-play-again-without-restarting-the-ps5) or restart the PS5 and jailbreak it.
2. Start `GTA Mod Pack.elf` in Payload Manager.
3. Wait for "Open GTA VI now and load your save". The PS5 beeps twice then, unless beeps are off in its settings.
4. Stay in the world, not paused, until "Malice Menu is ready". That takes about 30 to 60 seconds, longer with many VIModLoader mods. You can play from then on.
5. About 45 seconds of play later GTA Shortcuts says "Ready". It waits while the game is paused.
6. GTA Sliders comes last, some seconds later. One that runs already gives way to the pack's.

## GTA Reset: play again without restarting the PS5

[`GTA Reset.elf`](GTA%20Reset.elf) is a small file of its own that comes with the pack.

**When you need it:** you closed GTA VI, or it crashed, and you want to play with the mods again. Malice Menu goes into the game once and ends when the game closes. The other mods stay and wait, and the pack doesn't start a second time while they run, so Malice Menu would be missing. GTA Reset clears them away. Without it you would have to restart the PS5 and jailbreak it again. It also helps when you want to switch to a newer pack.

1. Save by hand and close GTA VI completely. GTA Reset does nothing while the game is open.
2. Start `GTA Reset.elf` in Payload Manager and wait for "Done". That takes about 10 to 60 seconds.
3. Start `GTA Mod Pack.elf`, and open GTA VI when it says so.

| It stops | It leaves running |
|---|---|
| GTA Mod Pack, VIModLoader, GTA Replay, Malice Menu, GTA Shortcuts | Leonida Enhanced, ps5debug-NG, ViceTuner, GTA Sliders, and everything that is not from the pack |

The pack goes on with the ones that still run, and replaces GTA Sliders with its own. Your settings, favorites and saves are not touched.

**You still have to restart the PS5** when GTA Reset says that something is still running, or when the console itself crashed or turned off. Its log is `/data/gta-mod-pack/reset.log`.

It is confirmed on a PS5 on firmware 14.42. Its source is in [`source/gta-reset-1-source.tar.gz`](source/gta-reset-1-source.tar.gz).

## Unfinished missions in GTA Replay

Turn on "Show unfinished missions" in its menu. An unfinished one starts only when you choose it a second time, after a warning. Quitting it puts your story back. **Finishing it counts**, and only a manual save from before takes that back, so make one in a separate slot first.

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

**Not updated by the script:** Leonida, which has its own releases, and what is built into the pack: VIModLoader, GTA Replay, Malice, GTA Shortcuts and GTA Sliders. Those need a new build of the pack.

## If it stops

The PS5 shows a message that starts with "Stopped:" and says what to do. Nothing has been started yet when it is about Payload Manager's list or Autoload, an open game or mods that run already.

| Log | From |
|---|---|
| `/data/gta-mod-pack/start.log` | this file: what it started, and when |
| `/data/malice_loader.log` | Malice |
| `/data/mission-replay/replay.log` | GTA Replay |
| `/data/mod-shortcuts/loader.log` | GTA Shortcuts |
| `/data/body-sliders/log.txt` | GTA Sliders |
| `/data/gta-mod-pack/reset.log` | GTA Reset |

`python3 tools/together.py --log` fetches the first four and VIModLoader's.

A mod that does not go in never holds back the ones after it. At the end a message says which ones are missing: "Not loaded this time: ...". Malice gets up to four goes when the save is not loaded yet or the game is paused, and GTA Shortcuts and GTA Sliders always come last.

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
| `gta-mod-pack/` | source of the single file, its tests, and in `parts/` the five builds in it |
| `source/` | the whole source of GTA Replay, GTA Shortcuts, GTA Sliders and GTA Reset, and how the others differ from the originals. Malice: `malice-beside-3.patch` on commit d82dfd8, then `malice-beside-8.patch`. VIModLoader: 32 bytes of beta 0.35 |
| `tools/` | `together.py`, the same from a computer, one mod more each time. It wants the files of `gta-mod-pack/parts/` next to it |
| `licenses/` | notices of what the mods contain, see [LICENSES.md](LICENSES.md) |
| `docs/` | what we learned about the game on this console |

Build: `make PS5_PAYLOAD_SDK=...` in `gta-mod-pack/` makes `gta-mod-pack.elf`, which is `GTA Mod Pack.elf` here. It needs ps5-payload-sdk of 2026-12-17 or newer. An older one does not know firmware 14.42.

The version without VIModLoader, malice-beside-3.elf, is in the history: commit c428eff.
