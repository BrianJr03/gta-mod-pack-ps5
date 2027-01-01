# GTA 6 Mod Manager PS5

**Run your GTA VI mods together on a jailbroken PS5, from one file.**

Start [`GTA6 MM.elf`](GTA6%20MM.elf), and a page opens on your TV. Choose your mods, press Start, open the game when it tells you to, and load your save. The pack starts up to seven mods, and more that you add yourself, in the order that lets them work side by side, waits for each one, and shows you if one didn't load.

From 3.25 the file is called `GTA6 MM.elf`. Up to 3.24 it was `GTA Mod Pack.elf`: an entry you already have under that name keeps working, and the pack recognizes both names.

![The control page of GTA 6 Mod Manager, with a switch for each mod](docs/control-page.png)

- **Replay missions** you finished, with strangers and side jobs, and keep your favorites.
- **Change Lucia's and Jason's bodies** with sliders and presets.
- **Use a mod menu**, and load mods such as Kerosene, SuperGTA, VI Emotes, Homestead, Fight Club VI and the Real Vehicles Pack.
- **Raise the frame rate** and change the picture, camera and weather.
- **See every mod's buttons** by holding L1.
- **Add your own mods**, and choose when each one starts.
- **Switch mods on and off** from the TV or your computer, and save your choices as [profiles](#the-control-page).
- **Play again without restarting the PS5**, with [Stop the mods](#play-again-without-restarting-the-ps5).

| Works with | |
|---|---|
| Game | GTA VI **PPSA38500**, version **01.003.001** only |
| Console | Jailbroken PS5 with Payload Manager. Tested on firmware 14.42 |

**[Set it up](#set-up-once)** · **[Start it each time](#each-time)** · **[The control page](#the-control-page)** · **[Play again](#play-again-without-restarting-the-ps5)** · **[If it stops](#if-it-stops)** · **[Releases](../../releases)**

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

Leonida Enhanced has to be in the list while it is switched on, and ps5debug-NG while Malice Menu is. Without ViceTuner the pack goes on.

> Malice Menu is made by [Bryce4643](https://github.com/Bryce4643/Malice-Menu-and-QoL-Enhancements) and is included with the author's permission. It has no open license, so ask Bryce4643 before you share it or build on it. The licenses of all parts are in [LICENSES.md](LICENSES.md).

## Status

**Tested: 3.25.1 with [VI.QSSR](https://github.com/Clippy95/VI.QSSR) 0.2.7 on a PS5 on 2026-12-30** (PPSA38500, 01.003.001, firmware 14.42): QSSR upscaled from 1080p to 1440p while all the pack's mods ran (Leonida Enhanced on, and once off), and Malice Menu loaded and worked beside it over a long session. ViceTuner was off: it makes VI.QSSR skip itself. VI.QSSR worked both started by hand and added on the page and moved to the top. See [VI.QSSR](#viqssr).

**Tested: 3.25 ran on a PS5 on 2026-12-30** (PPSA38500, firmware 14.42), with the page on the TV: the page opened by itself, starting and stopping the mods with GTA VI closed, and the mods in the game. Installing it from the Payload Manager source worked too.

**Tested: pack 3.24 ran on a PS5 on 2026-12-30** (PPSA38500, 01.003.001, firmware 14.42), with the page on the TV and on a computer: starting the mods, an added mod, moving mods and back to the standard order, opening the mods' pages, Reset, and an update and back. Not tested yet: downloading an update from GitHub, and playing with the pack's mods in another order. [GTA Reset 2](#play-again-without-restarting-the-ps5) ran there with pack 3.20.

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

1. In Payload Manager, have **Leonida Enhanced** and **ps5debug-NG** (1.3.5 or newer) in the list, and **ViceTuner** if you want it. They are not in this file. Leonida Enhanced or Malice Menu can also be [switched off](#the-control-page) instead.
2. In its Autoload tab, take out VIModLoader, Mission Replay, Malice and Mod Shortcuts. Leonida and ViceTuner may stay.
3. Add GTA 6 Mod Manager to Payload Manager, either way:
   - **From its source, to get updates in Payload Manager:** in Settings, turn on **Multiple Payload Sources**. In **Manage Sources**, select **Add Source** and enter `https://raw.githubusercontent.com/BrianJr03/gta6-mod-manager-ps5/main/repo.json`. Then install **GTA 6 Mod Manager** from that source.
   - **By hand:** download [`GTA6 MM.elf`](GTA6%20MM.elf) and add it to Payload Manager.
4. Add **GTA Reset** too, for when the manager hangs. It has a source of its own: in **Manage Sources**, select **Add Source**, enter `https://raw.githubusercontent.com/BrianJr03/gta6-mod-manager-ps5/main/gta-reset.json` and install **GTA Reset** from it. If you added `GTA Reset.elf` by hand before (`local/gta-reset`), you can delete that entry from Payload Manager afterward.
5. VIModLoader's mods go on the PS5 as before, with `vimod.py`. See [Status](#status) for the ones that were tested in the pack.

## Each time

1. Save by hand and close GTA VI.
2. Start GTA 6 Mod Manager (`GTA6 MM.elf`) in Payload Manager. Its page opens on the TV.
3. Choose your mods and press **Start**. The pack remembers your choice for the next time.
4. Wait for "Open GTA VI now and load your save".
5. Stay in the world, not paused, until "Malice Menu is ready". That takes about 30 to 60 seconds, longer with many VIModLoader mods. You can play from then on.
6. About 45 seconds of play later GTA Shortcuts says "Ready". It waits while the game is paused.
7. GTA Sliders comes last, some seconds later. One that runs already gives way to the pack's.

If the page says "Stop the mods first", some are still running from before. Press **Stop the mods**, then Start.

## The control page

It opens on the TV by itself. On a computer or phone in the same network, go to port 9895 of your PS5, for example `http://192.168.1.50:9895`.

| On the page | What it does |
|---|---|
| The switches | Turn each mod on or off, in two groups: before GTA VI opens, and after your save loads. ps5debug-NG follows Malice Menu. Changes made while the mods run apply the next time they start |
| **Change order** | Shows arrows to start a mod earlier or later. **Done** hides them again. See [the order](#your-own-mods-and-the-order) |
| **Add a mod** | Puts a mod from Payload Manager's list into this one, up to 12 |
| **Profiles** | "Everything" and "Only Replay and Sliders" are there already. You can save up to 8 of your own. Each remembers its mods and their order |
| **Start** | Starts the mods that are on. Nothing starts before you press it. On the TV it is already highlighted when the page opens, so Cross starts them |
| **Status** | Shows each mod as it loads, which ones did not load, and the log |
| **Open page** | Next to a mod that runs and has a web page: GTA Replay, GTA Sliders and ViceTuner. For a mod you added, choose it on a computer and type the port of its page |
| **Settings** | **Home layout**: *Start first* (the list of mods, with Start ready) or *Launcher* (your profiles as big tiles, with **Customize mods** for the list). **Theme**: Night teal, Neon, Deep blue or Ember. Both are saved on the PS5, so the TV and your computer always show the same. **Start the mods by themselves**: the pack then starts your last choice without waiting for the button. Each time, a notification shows the address to open on your computer to turn it off again. **Reset** is here too. On a computer, the pages of the mods can also open by themselves in new tabs as the mods start: off at first, keep the manager open and allow pop-ups for it |
| **Updates** | Installs a new version of the pack, and goes back to the one before. See [Update the pack](#update-the-pack) |
| **Stop the mods** | Clears them away, so that you can start again. Leonida Enhanced and ViceTuner keep running for the next game. See [the next part](#play-again-without-restarting-the-ps5) |
| **Reset** | In Settings, under Troubleshooting. GTA Reset is built in: it searches for the pack's mods and ends them, even when the page says that nothing is running. It also ends Leonida Enhanced and ViceTuner when they are switched on, so that the next Start loads them fresh |

On the TV, the D-pad moves, Cross chooses and L1 goes back. On a computer, each tab has its own address (such as `#status`), so you can bookmark it. The mods of VIModLoader, such as Kerosene, are switched on its own page, which opens on the PS5 only.

The page has no password: anyone in your home network can open it. Don't forward its port to the internet.

If the page does not open, go to `127.0.0.1:9895` in the PS5's browser. If it says that the pack has stopped, start `GTA6 MM.elf` again and it comes back by itself. Your choices are kept in `/data/gta-mod-pack/settings.txt`.

### Your own mods and the order

1. Put the mod's `.elf` file into Payload Manager.
2. Press **Add a mod** on the page and choose it. It is added at the end of the list, after your save is loaded.
3. If it has to start earlier, for example before GTA VI opens, press **Change order** and move it with the arrows.

The manager starts an added mod as it is and can't tell if it works in the game. "Stop the mods" ends it too, if the pack could tell which program it is. Otherwise it runs until the PS5 restarts.

The pack's own mods can be moved as well. The first time you press **Change order**, a warning comes. **Only the standard order is tested.** In another one a mod may not load, or the game may crash. **Standard order** puts them back. Malice Menu can't start before GTA VI, and ps5debug-NG goes with it.

### Update the pack

**Updates** shows when a new version is out. The page downloads it from this repository, the pack checks that it arrived whole, and the page opens again with the new version. On a computer you can also choose a file there.

- **Go back** returns to the version you had before.
- If a new version does not start, the one before goes on by itself.
- The file in Payload Manager stays as it is and starts the version you chose. If you put a different version there yourself, or Payload Manager updates it from the source, that one is used.
- To check for a new version, the page asks GitHub each time it is opened.

New versions are kept in `/data/gta-mod-pack/versions`. This works from 3.21 on. Put this version into Payload Manager yourself once if you have an older one.

## Play again without restarting the PS5

**When you need it:** you closed GTA VI, or it crashed, and you want to play with the mods again. Malice Menu goes into the game once and ends when the game closes. The other mods stay and wait, so they have to be cleared away before Malice Menu can load again.

1. Save by hand and close GTA VI completely. Nothing is stopped while the game is open.
2. Press **Stop the mods** on the page. That takes about 10 to 60 seconds.
3. Press **Start**, and open GTA VI when it says so.

**After many rounds,** or when GTA VI crashed soon after the mods went in, press **Reset** (in Settings, under Troubleshooting) instead of **Stop the mods**. It closes every mod that the pack starts, so that nothing builds up between rounds.

**GTA Reset is part of the manager now.** Its Reset button runs the same code as **[`GTA Reset.elf`](GTA%20Reset.elf)**, built from the same files, so the two always close and keep the same mods. The manager also does it by itself in two cases:

- **VIModLoader or GTA Replay still run from an earlier run** when you start the manager: the page says so, and **Stop the mods** then closes all of them, as Reset does.
- **The manager that runs doesn't answer** (it hangs, or it is pack 3.18 or older, without a page): starting `GTA6 MM.elf` again ends it and its mods first, then goes on. Its log is `/data/gta-mod-pack/reset.log`.

Keep `GTA Reset.elf` in Payload Manager anyway, [from its own source](#set-up-once), for when the manager can't even be started again. When the page is open, it asks the pack to reset the mods and leaves the page open. Use version 5, which is the one here (4 does the same): version 1 closes the pack and its page too, and versions 2 and 3 leave Leonida Enhanced, ViceTuner and (without the page) GTA Sliders running.

| | Stopped | Left running |
|---|---|---|
| **Stop the mods** | VIModLoader, GTA Replay, Malice Menu, GTA Shortcuts, GTA Sliders | Leonida Enhanced, ViceTuner, ps5debug-NG, [VI.QSSR](#viqssr), and everything that is not from the pack |
| **Reset** and GTA Reset | The same, and Leonida Enhanced and ViceTuner when they are switched on and in Payload Manager's list, so that the next Start can load them again. Without the page, GTA Reset stops the pack too | ps5debug-NG, which lives inside the PS5's own system and never starts twice, Leonida Enhanced and ViceTuner when they are switched off, [VI.QSSR](#viqssr), and everything that is not from the pack, such as the jailbreak (kstuff, the ELF loader, Payload Manager, nanoDNS, ShadowMountPlus, FTP) |

The mods you added are stopped too, except VI.QSSR, also by GTA Reset: the pack keeps a list of the ones it started in `/data/gta-mod-pack/added.txt`. The next Start loads again what was stopped, and goes on with the ones that still run. Your settings, favorites and saves are not touched.

**You still have to restart the PS5** when you are told that something is still running, or when the console itself crashed or turned off. The log of GTA Reset is `/data/gta-mod-pack/reset.log`.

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

The PS5 and the page show a message that starts with "Stopped:" and says what to do. Nothing has been started yet when it is about Payload Manager's list or Autoload, an open game or mods that run already.

| Log | From |
|---|---|
| `/data/gta-mod-pack/start.log` | this file: what it started, and when. Also on the page, under Status |
| `/data/malice_loader.log` | Malice |
| `/data/mission-replay/replay.log` | GTA Replay |
| `/data/mod-shortcuts/loader.log` | GTA Shortcuts |
| `/data/body-sliders/log.txt` | GTA Sliders |
| `/data/gta-mod-pack/reset.log` | GTA Reset, and the manager when it ended one that didn't answer |

`python3 tools/together.py --log` fetches the first four and VIModLoader's.

A mod that does not go in never holds back the ones after it. At the end a message says which ones are missing: "Not loaded this time: ...". Malice gets up to four goes when the save is not loaded yet or the game is paused, and in the standard order GTA Shortcuts and GTA Sliders come last.

GTA Replay waits for VIModLoader up to three minutes, and up to one minute when VIModLoader does nothing, for example with all its mods off.

## VI.QSSR

From 3.25.1, the pack's mods run beside [VI.QSSR](https://github.com/Clippy95/VI.QSSR) (Sony's QSSR upscaler as a GTA VI mod, by Clippy95). Before 3.25.1, Malice Menu didn't load next to it (`cannot ask for memory (room 0x0 ...)` in `/data/malice_loader.log`).

**The order matters: VI.QSSR first, then the other mods, and all of them before GTA VI opens.** VI.QSSR sets itself up the moment the game starts. Started after Malice or after the game, it may skip itself.

1. Restart the PS5 and jailbreak it. VI.QSSR needs `libScePsmlMfsr2b.prx` in `/data/VI-QSSR/`, which is not included anywhere here.
2. Start VI.QSSR in either of two ways:
   - **From the manager:** add `VI.QSSR.elf` to Payload Manager. On the page, press **Add a mod** and choose it. It is added at the end, so move it to the top of the list with the arrows. Save it as a [profile](#the-control-page) to keep that order.
   - **By hand:** start VI.QSSR from Payload Manager (or send it to the ELF loader) before you start GTA 6 Mod Manager.
3. In GTA 6 Mod Manager, **switch ViceTuner off**, then press Start as usual and open GTA VI when the page tells you to. In versions after 3.25.1 the page does this for you: once VI.QSSR is added, ViceTuner is switched off, and only one of the two can be on at a time (switching one on switches the other off).
4. Turn QSSR on in the game under Settings > Display > Upscaling.

- With ViceTuner running, VI.QSSR skips itself ("incompatible renderer"). ViceTuner keeps running until the PS5 restarts, so restart first if it already ran. The page says so when VI.QSSR is on and ViceTuner still runs.
- With Leonida Enhanced 3.4.0, VI.QSSR's Upscaling menu doesn't show ("Display menu unavailable"), but QSSR still runs with its saved settings. Switch Leonida off to change them.
- **40 FPS with QSSR:** in the game's Settings > LEONIDA, switch on **40 FPS** and **120 Hz**, and keep **1080p** (and 720p) off. With 1080p on, VI.QSSR skips itself ("QSSR skipped. Check Leonida resolution and Pro settings."). Close and reopen GTA VI after the change. Tested: QSSR active at 1080p to 1440p, and Leonida measured 39.4 FPS at 120 Hz. The TV must accept 120 Hz.
- Malice logs "VI.QSSR is in the game too, it stays in use" when it loads beside it.
- VI.QSSR waits for each new run of GTA VI by itself. From 3.26, Stop the mods, Reset and GTA Reset 4 and 5 leave it running (unless you switch it on under "Stop the mods when GTA VI closes" in Settings), and the next Start does not send it again (the log says "VI.QSSR runs already"), also when you added it on the page. It can also be stopped and started again in the same PS5 session (tested three times in a row with 3.25.1). Only one copy can run at a time: if you started it by hand, don't add it on the page as well.

## Good to know

- Malice goes in after the first three and in three stages, a few seconds apart. The build that did it all at once crashed the game.
- With several versions of Leonida or ps5debug in the list, the newest name is used.
- It turns on VIModLoader's "datos" setting (`/data/vp_mode`), which this copy of the game needs.
- Gray in this Malice: FOV, camera shake, the picture options, dead bodies, dismemberment, explosions, prone, smooth steering, Malice Radio, friendly fire, X in the Story Recap, skipping the intro logos. Leonida has nearly all of them.
- Use only one mod at a time for weather, time of day, clothing, FOV and vehicles.
- The list of GTA Shortcuts is `/data/mod-shortcuts/shortcuts.txt`; edit it over FTP.
- Replay missions with GTA Replay. Malice's own replay has the locked door problem in Coffee Break.

## What is in here

| Folder | Content |
|---|---|
| `gta-mod-pack/` | source of the single file, its page in `web/`, its tests, and in `parts/` the five builds in it |
| `gta-reset/` | GTA Reset: its start and how it asks the page. The reset itself is the pack's own, in `gta-mod-pack/src/reset.c` |
| `source/` | the whole source of GTA Replay, GTA Shortcuts and GTA Sliders, and how the others differ from the originals. Malice: `malice-beside-3.patch` on commit d82dfd8, then `malice-beside-8.patch`, then `malice-beside-9.patch`. VIModLoader: 32 bytes of beta 0.35 |
| `tools/` | `together.py`, the same from a computer, one mod more each time. It wants the files of `gta-mod-pack/parts/` next to it |
| `licenses/` | notices of what the mods contain, see [LICENSES.md](LICENSES.md) |
| `docs/` | what we learned about the game on this console, [how the control page was built](docs/mod-manager-page.md), and guides for working on it: [design](docs/design.md) and [engineering](docs/engineering.md) |

Build: `make PS5_PAYLOAD_SDK=...` in `gta-mod-pack/` makes `gta-mod-pack.elf`, which is `GTA6 MM.elf` here (`GTA Mod Pack.elf` up to 3.24). It needs ps5-payload-sdk of 2026-12-17 or newer. An older one does not know firmware 14.42.

The version without VIModLoader, malice-beside-3.elf, is in the history: commit c428eff.

## Working on the manager

Designers start with [docs/design.md](docs/design.md), programmers with [docs/engineering.md](docs/engineering.md). Test every change of the page on a real PS5: the blank TV screen never shows on a computer.
