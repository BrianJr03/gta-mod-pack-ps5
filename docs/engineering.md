# GTA 6 Mod Manager: engineering guide

How the pack and its web page fit together, the rules that keep users' consoles working, and how to test a change. Read it before touching `gta-mod-pack/`. Designers start with [design.md](design.md); the story of how the page came to be is in [mod-manager-page.md](mod-manager-page.md).

Line references are to `main` with the Start first layout (#8) and drift as the code changes: search for the name next to them.

**Contents:** [1. The system](#1-the-system) · [2. Build](#2-build) · [3. The HTTP API](#3-the-http-api) · [4. The page in the browser](#4-the-page-in-the-browser) · [5. Rules that must hold](#5-rules-that-must-hold) · [6. Testing](#6-testing) · [7. Shipping a change](#7-shipping-a-change) · [8. Planned work](#8-planned-work) · [9. Open items](#9-open-items)

## 1. The system

GTA 6 Mod Manager is one PS5 payload, `GTA6 MM.elf` (`GTA Mod Pack.elf` up to 3.24). It starts the bundled mods in order and runs a small web server on port **9895**. The same page is opened in two places:

| Where | Address | Input | Gets |
|---|---|---|---|
| PS5 browser (the TV) | `127.0.0.1:9895` | D-pad and Cross, arriving as arrow keys and clicks | the core controls, no typing or files |
| A computer on the home network | `<PS5's IP>:9895` | mouse and keyboard | everything, plus ports, installing from a file and auto open |

The pack owns all state. The page keeps none of its own: it polls `/state` and redraws.

```
page.in.html + page.js --build.sh--> page.html --.incbin (parts.S)--> GTA6 MM.elf
                                                                        |
                         PS5 browser / laptop <--- HTTP :9895 ---- panel.c
                                                                        |
                                                        /data/gta-mod-pack/ (settings, logs, versions)
```

### Repo layout

- `gta-mod-pack/src/`: the C sources. `main.c` handles startup, the single-instance lock and the log. `panel.c` holds the HTTP server, state and settings. `order.c` handles the start order, `added.c` the user's own mods, `update.c` versions and SHA-256, `reset*.c` GTA Reset, and `parts.S` the embedded files.
- `gta-mod-pack/parts/`: the five bundled ELFs, embedded byte for byte.
- `gta-mod-pack/web/`: `page.in.html` (markup, CSS, early error reporter), `page.js` (the app, modern JS), `build.sh`, the generated `page.html`, and the Barlow fonts `a/b/c.woff2` (OFL).
- `gta-mod-pack/tests/`: a fake PS5 host (`fake_ps5.c`, `host.c`, `server.py`, `loader.py`), C unit tests, headless browser tests, and `docker.sh` with its `Dockerfile` to run them.
- `gta-reset/`: standalone GTA Reset (`main.c`, and `manager.c`, which asks the open page to reset). It builds the pack's own `src/reset.c` and `src/reset_ps5.c`; see [One reset](#one-reset-for-the-pack-and-gta-reset).
- `tools/`: Python helpers for the computer (`vimod.py`, `together.py`). `source/`: source archives and patches for the bundled mods. Also `docs/`, `licenses/`, `versions.json`, `repo.json` (the Payload Manager source), and the release ELFs at the root.

## 2. Build

- **Page:** `gta-mod-pack/web/build.sh <dir>` needs `typescript@5` and `acorn@8` in `<dir>/node_modules` (`npm i typescript@5 acorn@8`; without acorn it stops and says so). It compiles `page.js` to ES5 and leaves out comments and indentation (`build.sh:7`), refuses output that contains `</script`, syntax-checks it with `new Function`, then parses it and the early error reporter in `page.in.html` strictly as ES5 (`web/es5.cjs`, acorn `ecmaVersion: 5`). Anything that isn't ES5 fails the build with the line, column and the code around it. It then puts the output in the `@SCRIPT@` slot of `page.in.html`. **Always rebuild and commit `page.html`**, because the ELF embeds it, not the sources.
- **ELF:** run `make` in `gta-mod-pack/` with `PS5_PAYLOAD_SDK` set (SDK 2026-12-17 or newer, firmware 14.42). The one target, `gta-mod-pack.elf`, depends on `web/*` and `parts/*.elf` (`Makefile:6`).
- **Embedding:** `parts.S` `.incbin`s the five ELFs, `page.html` and the three fonts into `.rodata` (`parts.S:2-28`). Its `.section` directives are ELF-style, so it does not assemble on macOS. Use `tests/docker.sh` (see [Testing](#6-testing)).

## 3. The HTTP API

`panel.c` serves everything (`panel.c:733-786`). Every response carries `Connection: close`, `nosniff` and `X-Frame-Options: DENY`. Fonts are cached for a day and everything else is `no-store` (`panel.c:610-612`).

- **`GET /`** the page, **`/a.woff2 /b.woff2 /c.woff2`** the fonts.
- **`GET /state`** (`panel.c:532-562`): `version`, `phase`, `by_itself`, `stop_on_close`, `layout` (`start` or `launcher`), `theme` (`teal`, `neon`, `blue` or `ember`), the current and `ran_` choice (`on`, `order`), `added[]` (`id`, `n`, `file`, `path`, `port`, `missing`, see [Added mods](#added-mods); `stays`: Stop and Reset leave it running, as VI.QSSR; `also`: stopped when GTA VI closes), `profiles[]`, `qssr[]` and `tuner_runs` (see [ViceTuner and VI.QSSR](#vicetuner-and-viqssr)), `mods{id: state}`, `unlisted[]`, `use`, `before`, `starter`, `says`, and the tail of `start.log`. The buffer is 96 KB (`panel.c:705`).
- **`GET /list`**: payloads in Payload Manager that can be added (`panel.c:565`).
- **POST** `/note /on /by-itself /stop-on-close /also-stop /look /profile /drop /add /port /remove /start /stop /reset /back /switch /quit /install` (`panel.c:752-786`). Each answers 200 with an empty body, or 409 with a message to show the user. `/look` takes `<layout> <theme>` (one space, no newline, for example `launcher teal`) and refuses any name not in `LAYOUT` or `THEME` in `panel.c` with "That look is not known.", so a bad value can never reach the page.
- **Guards:** `host_ok` accepts only `localhost` or a numeric IP as the Host (`panel.c:633`), which blocks DNS rebinding. Every POST needs the `X-GTA-Mod-Pack` header (`panel.c:747`), which another site's page can't send without a preflight. A laptop that opens the page as `ps5.local` gets a 403, so docs must say "the PS5's IP address".

### State and storage

- The page polls `/state` every second, or every 5 s when the tab is hidden unless auto open is on (`page.js:375`), and redraws only when the text changes. It reloads itself when `version` changes (`page.js:191`).
- Saved on the PS5 under `/data/gta-mod-pack/` (`panel.h:10-13`, `update.c:12-13`): `settings.txt` (switches, order, profiles, `by_itself`, `layout=` and `theme=`, `stop_on_close`, `stops_on_close`; a key it doesn't know is skipped, so older files load with the stop off and each added mod as Reset has it), `start.log`, `version.txt`, `handover.txt`, `versions/`.
- Saved per browser in `localStorage`: only auto open, so the laptop's choice doesn't affect the TV. Everything else people choose (switches, order, profiles, Start by itself, the home layout and the theme) is saved on the PS5, so the TV and the laptop always match.

- **Older versions and the new lines.** `load()` skips any line it doesn't know, so 3.25.1 and older read a file with `layout=`, `theme=`, `stop_on_close=` and `stops_on_close=` without trouble. They write the file without those lines, though, so going back to one of them and changing a setting returns the look to Start first. An unknown `layout=` or `theme=` value (a newer version's theme) also falls back to the first entry of its list.

### Added mods

- An added mod is kept as Payload Manager's `slot` and `filename` (`settings.txt`, `mod=`), and started with `/loadpayload:<slot>` on port 8084. The pack never holds the file itself.
- **Where its file is:** Payload Manager's `/list_payloads` gives each item a `path`. The pack keeps it in memory per added mod (`Added.path`, never saved), from `look()` when it starts, `/add`, the Add a mod list (`offer()`) and the end of every Start. A path that is too long (384 bytes or more) or holds a `?` (a letter `json_string()` could not keep) is treated as not known.
- **`missing`** is true when that path is known and `stat()` says nothing is there any more (`ENOENT` or `ENOTDIR`, `file_gone()` in `order.c`). Any other answer, an empty path or an older Payload Manager without `path` counts as there, so a mod is never left out by mistake. The check runs on every `/state` (at most 12 `stat()` calls, outside the lock): the page polls about once a second, and a `stat()` costs far less than asking Payload Manager for its list, which takes a 512 KB answer and up to 4 s.
- Payload Manager lists a slot from its own records, not from the file, so deleting only the `.elf` keeps it in the list and its `/loadpayload` fails. Deleting the slot's folder, or removing it in Payload Manager, takes it out of the list: then it shows in `unlisted[]` instead. The page treats both as Missing. Payload Manager's own guide asks other payloads not to read or write `/data/pldmgr/`; a `stat()` of the path it publishes opens nothing there.
- **At Start** (`run_extra`, `order.c`): an added mod that isn't in the list, or whose file is gone, is not started. Its state is `failed`, `start.log` gets "<name>: its file is gone from <path>, so it is left out", and the run ends with "Not loaded this time: <name>. The other mods keep running." The rest start as usual.
- When the file is put back at the same path, the next `/state` clears `missing`. A copy that comes back under another slot is found by its file name the next time the list is read (Start, Add a mod, or a restart of the pack).

### ViceTuner and VI.QSSR

ViceTuner makes VI.QSSR skip itself ("incompatible renderer", #34), so while both are there only one of them is on. The pack enforces it in `panel.c` (`one_of_two`), so the TV and the laptop always agree; the page only mirrors it for an instant redraw.

- **There:** VI.QSSR is any added mod whose name or file contains `qssr` (any case). ViceTuner counts only when `look()` found it in Payload Manager's list (`g.listed[M_TUNER] == 1`; not while that is unknown). `/state` lists the QSSR ids in `qssr[]` only while both are there, so an empty `qssr` means no rule.
- **Once, by default:** whenever the pack learns what is there (`look()` at start and after every Start, `/add` of a QSSR mod) and finds both on, in the switches or in a saved profile, it switches ViceTuner off and saves `settings.txt`. Nothing else remembers it: no new settings line. The saved `on=` is the memory, and since the radio rule keeps both from being on again, it never acts a second time unless something outside the rule (an older version, a hand-edited file) turns both on.
- **Radio on `/on`:** when the only change is ViceTuner switched on, it stays and QSSR goes off. Any other request with both on (QSSR switched on, a profile picked, anything else) keeps QSSR and drops ViceTuner. Both off is fine.
- **Profiles:** `/profile` drops ViceTuner from a profile with both on. The page's built-in "Everything" leaves ViceTuner out while `qssr` is not empty.
- **`tuner_runs`:** `look()` also reads Payload Manager's `/processes_list` and is true while a `vicetuner` process runs. Stop and Reset leave ViceTuner running, so with QSSR on the page says to Restart the PS5.
- No new line in `settings.txt`, so older versions read it as before. Going back to 3.25.1 keeps the last switches, but that version lets both be on again.

### Updates

1. The browser fetches `versions.json` from GitHub (`LIST`, `page.js:16`). It accepts an entry only if the version and SHA-256 look right and the `url` matches `FROM`, which accepts both the `gta6-mod-pack-ps5` and the `gta6-mod-manager-ps5` prefixes.
2. It downloads the ELF and POSTs it to `/install` with `X-SHA256` (`install`, `page.js:217`).
3. `update_install` checks the hash (when `X-SHA256` is sent), the ELF magic and the embedded `GTA-MOD-PACK-VERSION=` marker, writes `versions/<v>`, sets `use` to it and `before` to the running version, and deletes older kept files (`update.c:226-246`). `/back` swaps `use` and `before` (`update.c:248`), so the previous version is always kept.

### Early error reporter

A tiny ES3-safe script in `page.in.html:103-110` runs before the main one. It hooks `window.onerror`, shows the fault on the page, and sends up to 10 lines to `/note`, which writes them to `start.log` (fewer than 60 lines, `panel.c:757`). So a script the PS5 can't parse still leaves a trace. Keep it first and keep it ES3.

## 4. The page in the browser

### TV or laptop

`onTv` (`page.js:26`) is true for `127.0.0.1` and `localhost`. It hides typing and file features (port field, `.elf` upload, auto open), decides whether "Open page" links get a `target`, and keeps the TV out of the hash routing (see [Back, reload and hover](#back-reload-and-hover)).

### D-pad mode and Cross

- An arrow key calls `setPad(true)`, which adds `body.pad` (`page.js:315`, `:349`). The TV starts in D-pad mode (`:316`), so Cross on open presses the focused Start, not whatever lies under the pointer. On the laptop, `body.calm` hides the ring on Start until the first key, since script focus would draw it for a mouse. A mouse move of 12 px or more turns it off, except within 500 ms of a key (`:317-320`).
- `.pad :focus` draws the focus ring (`page.in.html:24`), because focus set from script doesn't always match `:focus-visible`. `.pad *` hides the pointer. The ring is a `box-shadow`, so a control's own outline must be a `border`: a rule like `#add{box-shadow:…}` outranks `.pad :focus` and hides the ring (#17, checked in `test_page.cjs`).
- Cross arrives as a click wherever the pointer is. In D-pad mode `mousedown` is canceled (`:321`), and a real click goes to `document.activeElement`. Links are re-clicked behind the `mine` flag (`:322-326`).

### Spatial navigation (`move`, `page.js:352-372`)

- With nothing focused, it goes to `d-no` when a dialog is open, otherwise to Start (`go`, `:354`); if that id isn't on screen, nothing happens instead of throwing. Left from `#detail` goes back to the selected row. Left and Right inside a `.line` walk the row, then jump into `#detail`. Down from `nav` goes to the first control in `main`. Up into `nav` from the page lands on the open tab, not the nearest one (`:371`). Left and Right stay in their part of the page, the tabs, the page or the bar with Start (`zone`, `:366`): Right from Start does nothing, instead of jumping to the details panel's GitHub link or to Reset.
- Otherwise it scores every `button:not(:disabled), a[href], input` inside `#dialog` (when one is open) or the document: gap, plus side offset ×3, plus alignment ×0.05.
- Elements without an `offsetParent` are skipped (`:366`). That covers `display:none`, but **not** `visibility:hidden` or `opacity:0`: those still take focus while invisible. A control that is itself `position:fixed` has no `offsetParent` either, so the D-pad can never reach it.
- In an input, Left and Right stay in the field and Up and Down leave it. Enter blurs `#port` or saves the profile name (`:346`).

### Redraws and focus

`draw()` rebuilds the content with `innerHTML` and puts focus back by element id (`page.js:135`, `:150`). On its first run it focuses Start (`go`), so the TV needs 0 presses to start (in D-pad mode, so Cross presses it). It skips the redraw while `#port` has focus. It also sets `document.title` to the open tab ("Status · GTA 6 Mod Manager", "Stopped · …" on the stopped screen). **Every focusable element needs a stable, unique id.** The ids in use, which the tests also depend on:

- Per item: `t-<tab>`, `m-<mod>`, `up-<mod>`, `down-<mod>`, `w-<mod>`, `s-<mod>`, `p-<n>`, `o-<n>`.
- Per added mod: `c-<mod>`, its switch for the stop when GTA VI closes, shown on Settings only while `closed` is on.
- Per item: `l-<layout>` (the Home layout buttons on Settings, `aria-pressed`) and `th-<theme>` (the Theme buttons under it, `aria-pressed`, action `theme`).
- Single: `go auto closed save del add order usual reset check update switch back pages seen remove src web port pname file retry custom upd d-yes d-no`, plus the containers `#tabs #main #bar #dialog #detail #state`. `auto` (Start by itself), `closed` (Stop the mods when GTA VI closes) and `reset` live on Settings; `order` is Change order (it reads "Done" while the arrows show).
- `up-<mod>`, `down-<mod>` and the "Pinned" mark exist only in Change order (`ordering`). Outside it they aren't rendered at all, so the D-pad can't land on them.
- **Launcher** (`S.layout==='launcher'`): `home()` is true while Customize (`custom`) is closed. Home shows the profiles as `.tile` buttons (the same `p-<n>` ids and `profile` action, `aria-pressed` on the one whose mods are on now, `nowAt()`), `save` as the "+ New profile" tile (while fewer than 8 are saved), `custom` ("Customize mods") and the `.strip` with the last run (`S.ran`). On the laptop, home also has the Updates card (`upd`) and `groups()` at right. `custom` shows the Start first arrangement with `custom` reading "Back to profiles" beside Change order. Start (`go`) reads "Start <profile>" when the mods that are on match a profile. Left or Right from Start on home goes to the tile beside the current one, and Cross on a tile picks it and returns the focus to Start. Changing tab ends Customize, and so does a switch to Start first from the other screen.
- **Theme:** `draw()` sets `<html class="theme-<S.theme>">` from every `/state`, and when it changes also sets `<meta name="theme-color">` to the new `--surface`. The names are `THEME` in `panel.c` (`teal` first, the fallback) and `THEMES` in `page.js` (with their labels); the colors are `.theme-<name>` blocks in `page.in.html` (Night teal is `:root,.theme-teal`, so a `.chip` with a theme's class shows that theme's colors inside any other). The `theme` action sets `S.theme`, redraws and sends `/look` with the current layout, so the preview is immediate.

Every control dispatches through `data-a` / `data-v` (`act()`). Rows and buttons come from shared builders, `sw()` (a switch row: the mods, Start by itself, auto open), `btn()`, `modRow()`, `line()`, `groups()` and `profileRow()`, so a second home layout can arrange the same controls. Dialogs open on a safe button (`d-yes` for save, `o-0` for add, otherwise `d-no`, `:156`). `close()` returns focus to `from` (`:244`), and `follow()` moves to the other arrow when one becomes disabled (`:254`).

### Back, reload and hover

- One history entry stands while something is open for L1: a dialog, Change order, Customize (Launcher), or (on the TV) a tab other than Mods. `settle()` (`page.js:242`, run by every `draw()`) pushes it with `guard()` and, when that thing ends another way (Done, Escape, Cancel, a tab), takes it back with `history.back()` and a `skip` flag, so L1 never does nothing. L1 is the browser's Back: `popstate` (`:309`) closes a dialog first, then ends Change order, then Customize, then returns to Mods, and only then leaves the page. Escape does the same (`:345`). A reload on that entry finds it again (`history.state===1`).
- **Tabs in the address, laptop only.** `go()` sets `location.hash` (replacing the entry when one stands for Change order) (`#mods`, `#status`, `#updates`, `#settings`), so each tab is a link, a reload keeps it, and back and forward move between tabs (`popstate` reads `fromHash()`, `:28`). The TV ignores the hash and always opens on the default tab with Start focused, so Triangle never strands it on another tab.
- Triangle reloads the page, which is safe only because all state lives on the pack.
- The pointer has to rest on a row for 180 ms before `#detail` changes (`:329-337`). Focus changes it at once.

### PS5 browser limits

`build.sh` lowers syntax to ES5 with `downlevelIteration:false` and adds **no polyfills**, then fails the build on any syntax that isn't ES5. It checks syntax only: an ES2015 API such as `Set` or `Object.assign` still gets through.

- **JavaScript:** use only APIs `page.js` already uses (`includes`, `find`, `closest`, `Math.hypot`, `localStorage`). `XMLHttpRequest` only, never `fetch` (`page.js:176`). Never spread or `for...of` over a `Set`, `Map` or iterator.
- **CSS:**

| Proven on the TV (ships in 3.24) | Not proven: avoid, or test on the console first |
|---|---|
| custom properties, flex and grid with `gap`, `clamp()`, `position:sticky`, `:focus-visible`, `place-items`, `fit-content()` | `:has()`, `:is()`, container queries, nesting, `@layer`, `color-mix()`, `backdrop-filter`, `aspect-ratio`, `inset`, `dvh`/`svh`, `subgrid` |

- **Layout:** the TV viewport is about 1540 × 700 (`page.in.html:94`). The core controls must fit without scrolling.

### Do and don't

- **Do** give every control a stable id and a `data-a` action, keep it a `button` or `a[href]`, and test all four D-pad directions, Cross, L1 and Triangle on the PS5.
- **Don't** hide a control with `visibility` or `opacity` (use `hidden` or `display:none`), make a control `position:fixed`, add an input that captures the arrow keys, add a second `pushState`, or use anything outside the lists above without a TV test.

## 5. Rules that must hold

Each rule protects people who already run the pack.

### Updates and the repo rename

- **`versions.json` keeps old-name URLs** (`raw.githubusercontent.com/BrianJr03/gta6-mod-pack-ps5/<sha>/...`, `versions.json:7`). The 3.24 page that users already have accepts only that prefix (`git show 1b2ceee:gta-mod-pack/web/page.js`, lines 16 and 198). A new-name URL fails silently, and those users never see the update.
- **New pages accept both prefixes** (`FROM`, `page.js:16`, checked at `:210`).
- **Never create a repo named `gta6-mod-pack-ps5` again.** GitHub's redirect from the old name would stop, and old packs would fetch from, and could install, whatever that repo serves.

### Names that must not change

The product is called **GTA 6 Mod Manager** wherever people read it. These internal names stay as they are:

- **The file name:** `GTA6 MM.elf` from 3.25, `GTA Mod Pack.elf` up to 3.24. `is_ours()` (`src/order.c:151`) recognizes the pack by its file name ("mod pack", "gta6 mm", "mod manager"). Without that, Add could offer the pack itself and the pack could start itself. Keep the old names in that list: users' existing Payload Manager entries and old release URLs use `GTA Mod Pack.elf`. 3.24 and older know only "mod pack", so a file for them must keep the old name (`repo.json` for 3.24, `tests/test_sources.cjs`).
- **`/data/gta-mod-pack/`** (`src/panel.h:10`): it holds settings, profiles, the kept versions and `start.log`. Renaming it would wipe everyone's setup.
- **The strings GTA Reset looks for** (`src/reset.c:20`): `"The mods are being started already"` and `/data/gta-mod-pack/start.log`. Change either and Reset stops finding the pack.

### PS5 browser engine

One version showed a blank TV screen yet worked on a laptop, and the cause was never found. Stay inside the lists in [PS5 browser limits](#ps5-browser-limits), keep the early error reporter, and test every build on a real PS5.

### One reset, for the pack and GTA Reset

- **One source:** what is closed, in which order, what stays (ps5debug-NG, the jailbreak, VI.QSSR, Leonida and ViceTuner when off or not in Payload Manager's list), the added mods and the messages are all in `src/reset.c`, with the console's side in `src/reset_ps5.c`. `GTA6 MM.elf` and `GTA Reset.elf` both build these files. Only the entry points differ: the page's `/stop` and `/reset` (`stop_mods` in `panel.c`), the pack's start when the one that runs doesn't answer (`take_over` in `main.c`), and `gta-reset/src/main.c`. `run_reset`'s first argument says which (`BY_GTA_RESET`, `FOR_THE_PAGE`, `AT_THE_START`).
- **Added mods** are known by `/data/gta-mod-pack/added.txt` (number, pid, keep, process name, after the PS5's boot time), which `added.c` writes and `reset.c` reads, so GTA Reset and a later start of the pack end the same ones. An entry from before a restart of the PS5 is ignored.
- **VI.QSSR** is recognized by its two texts and is never ended, and an added VI.QSSR is never sent twice in one PS5 session (`qssr_runs`: its lock, UDP 47992). Its code comes from Leonida's, so it holds one of Leonida's texts; the pack's own image holds VI.QSSR's texts (from `reset.c`), so `look_at` checks the pack first, then VI.QSSR, then the rest.
- **Enforced by the tests:** both Makefiles put `GTA-RESET-SOURCE=<SHA-256 of reset.c, reset.h, reset_ps5.c>` into the ELF. `test_sources.cjs` fails when the root `GTA Reset.elf` doesn't carry the hash of the files as they are, when the last line of `gta-reset/versions.txt` isn't that hash with the version in `gta-reset/src/main.c`, when a version appears there twice, or when `gta-reset.json` doesn't offer that file. For `GTA6 MM.elf`, the same check runs when the root file is the version in `panel.h`, that is at a release. `test_reset.c` runs all three entry modes on the same programs and checks that they end the same ones.
- **Stop the mods when GTA VI closes** (#32, off by default): `watch_game` in `panel.c` checks the game every 3 s while mods are being started, run or were left. `closed.c` counts the game as gone only after `GONE_AFTER` (10) seconds closed in a row, so a quick close and open again changes nothing. Then it runs the same stop as Reset (`do_stop(1, 1)`), once per close, and never starts anything by itself afterward, so it can't loop with Start by itself. Each added mod has its own switch under it, on by default as Reset has it, except VI.QSSR, which is off. The pack passes them to `run_reset_picked` (a `Picked`: one bit per number in `added.txt`, and `qssr` for a VI.QSSR started by hand, found by its texts). `run_reset` is the same with no pick, so the Reset button, Stop and GTA Reset behave as before. The jailbreak's names are in one place, `stays_by_name` in `reset.c`.
- **So, after any change to the shared files:** give GTA Reset a new version (`VERSION` in `gta-reset/src/main.c` and a new line in `gta-reset/versions.txt`), build it (`gta-reset/Makefile`), copy `gta-reset.elf` to `GTA Reset.elf` at the root and commit it, then point `gta-reset.json` (its own Payload Manager source, id `gta-reset` forever) at that commit in a second commit.

### Security

- Only `localhost` or an IP Host gets an answer, and every POST needs `X-GTA-Mod-Pack` (see [The HTTP API](#3-the-http-api)).
- **No GET changes anything** (`panel.c:733-745`).
- **No password:** anyone on the home network can use the page. Never make it reachable from the internet, and keep one-press actions on it harmless.
- **No outside CDNs, fonts or scripts.** The pack serves its own fonts. An outside file would blank the page offline and tell a third party who opened it.

### Focus safety

- A dialog keeps focus inside it and returns it where it came from on close.
- The D-pad must never be left with nothing focused. `page.js:354` recovers focus from `body`. The stopped screen (`:143`) has its own target, Try again (`retry`), which `draw()` focuses. While stopped, the arrows only bring the focus back to it, and Cross on it asks the pack again (`A.retry`).

### Size and accessibility

- **Size:** `page.html` is about 57 KB (59,753 bytes with the four themes, the Launcher polish, the Missing state and the ViceTuner and VI.QSSR notes; `build.sh` leaves comments and indentation out) and is sent in full on every load. Keep it under **64 KB**, with no images larger than an inline SVG. The fonts add about 46 KB on top and are cached.
- **Accessibility:** focus visible from across the room, targets of at least 48 px, `aria-label` on icon-only buttons, `role="dialog"` with `aria-modal`, state never shown by color alone, and text that holds up at the `clamp()` root size. Honor `prefers-reduced-motion`, which isn't used yet.

## 6. Testing

No computer test catches the blank TV screen, so every build also needs a run on a real PS5.

### The tests (`gta-mod-pack/tests`)

| Test | Checks |
|---|---|
| `test_panel.sh` | The HTTP API with curl: header and Host checks (403), profiles, order, added mods, ports, start and stop, game open or closed, Stop the mods when GTA VI closes (a relaunch, opened again while they stop, VI.QSSR switched on or not, one that can't be stopped), broken requests. |
| `test_update.sh` | The real `main.c` with `host.c` and `loader.py` (port 9021): install, switch, go back, a broken version, the handover. Builds `/tmp/e2e/{a,b,broken,c}`. |
| `test_switch.cjs` | The same updates in the browser. Run it after `test_update.sh`. |
| `test_page.cjs` (via `page.sh`) | TV layout and D-pad flow: the focus ring on Add a mod (#17), Start focused on open and Up into the list, the two groups, Change order (arrows only after it, its warning once, L1 and Escape end it), focus order, Cross, Triangle reload, L1 closes the dialog, starting twice. |
| `test_added.cjs` | Adding a mod, moving rows in Change order, Standard order, Reset on Settings, the Updates page with canned GitHub answers (old and new repo prefixes). |
| `test_pages.cjs` | "Open page" links, auto open (laptop only), the blocked-popup message, TV vs laptop Settings, the tabs in the address on the laptop (opened from a link, back and forward, Escape, reload, title) and the TV ignoring them. |
| `test_launcher.cjs` | The Launcher: the layout chosen on Settings with the D-pad on the TV and shown on an open laptop page and back, Start <profile> focused on open, Left/Right and Cross on a tile, Customize, L1 (dialog, Change order, Customize, leave), Escape and Back to profiles, and the theme picker (D-pad to it, Cross applies it at once, the other screen follows). `SHOTS=<dir>` saves its screenshots there. |
| `test_stopped.cjs` | The stopped screen: Try again has the focus, the D-pad keeps it there, and Cross brings the page back once the pack answers. |
| `test_missing.cjs` | An added mod whose file is deleted (#22): `missing` in `/state`, the Missing row and details on the TV and the laptop, the D-pad on and around that row, Start and the Launcher tiles counting it out, Start leaving it out with its log line while the rest run, "File missing" on Status, and the file put back. `SHOTS=<dir>` saves its screenshots there. |
| `test_qssr.cjs` | ViceTuner and VI.QSSR (#34), with `TUNER=1` (the fake lists both): settings with both on get ViceTuner switched off once and saved (also in a profile), a later choice survives a restart of the pack, the radio on `/on`, saving and picking profiles, the row notes on the TV and the laptop, the switch from the page, the Launcher's Everything tile, and the Restart note while ViceTuner still runs after Stop. `SHOTS=<dir>` saves its screenshots there. |
| `test_lost.cjs` | GTA Reset beside the open page, and the pack dying and coming back. |
| `test_closed.c` | When the game counts as gone: the wait, a relaunch, a stop by hand in between. |
| `test_order.c`, `test_reset.c`, `test_log.c`, `test_web.c` | Start order, `reset.c` (all three entry modes, VI.QSSR, the added mods' list), Malice log parsing, `web()` against `server.py` (port 18999). |
| `test_sources.cjs` | `repo.json` against `versions.json`, and `gta-reset.json`, `GTA Reset.elf` and `gta-reset/versions.txt` against the shared reset (see [One reset](#one-reset-for-the-pack-and-gta-reset)). |

### Setup and run (Docker)

`src/parts.S` uses ELF sections, so the fake PS5 only builds on Linux. `tests/docker.sh` does it all in a container (image `gta-fakeps5`, from `tests/Dockerfile`: Playwright's image plus gcc, make, python3, curl, netcat, procps, TypeScript and acorn). Start Docker first.

```sh
gta-mod-pack/tests/docker.sh         # build the page and the fake PS5, run every test: pass / FAIL / skip
gta-mod-pack/tests/docker.sh serve   # the fake PS5 on port 9895, to try by hand
```

The full run takes about 3 minutes. It rebuilds `page.html` from the sources, so a stale `page.html` shows up in `git status`. A failing test prints its last lines. `test_lost.cjs` is skipped, because it needs a computer build of GTA Reset (see [Open items](#9-open-items)).

**Trying it by hand** (`serve`):

- **TV:** open `http://localhost:9895` in a 1540 × 700 window. The arrow keys are the D-pad and a click is Cross.
- **Laptop:** open `http://<this computer's IP>:9895`. The server only accepts `localhost` or an IP address as the host.
- **Open or close the game after Start:** `docker exec fakeps5 touch /tmp/fake/game`, then `rm` the same file.
- **Make Malice Menu fail:** `docker exec fakeps5 touch /tmp/fake/malice-fails`.
- **ViceTuner and VI.QSSR:** the fake lists them only with `TUNER=1`, which `test_qssr.cjs` sets and `serve` doesn't.
- **Make an added mod go missing:** add FPS <Counter>, then `docker exec fakeps5 rm /tmp/fake/pl/fps.elf` (the fake makes it again each time it starts).
- **Settings and logs:** they're in `/tmp/fake/log`. A command sent by hand needs the header `X-GTA-Mod-Pack: 1`.
- **Stop it:** `docker rm -f fakeps5`. Stop it before a full run, which needs the same ports.

**Without the script** (on Linux, inside the container), build the fake PS5 and run the tests one at a time, in this order:

```sh
cc -std=gnu17 -D_GNU_SOURCE -g -Wall -Wextra -fsanitize=address,undefined '-DLOG_DIR="/tmp/fake/log"' \
  -o /tmp/fake_ps5 tests/fake_ps5.c src/panel.c src/order.c src/reset.c src/update.c src/added.c src/closed.c src/parts.S -lpthread
bash tests/test_panel.sh /tmp/fake_ps5
bash tests/page.sh /tmp/fake_ps5
node tests/test_added.cjs /tmp/fake_ps5
node tests/test_pages.cjs /tmp/fake_ps5
node tests/test_stopped.cjs /tmp/fake_ps5
node tests/test_launcher.cjs /tmp/fake_ps5
node tests/test_missing.cjs /tmp/fake_ps5
node tests/test_qssr.cjs /tmp/fake_ps5
bash tests/test_update.sh && node tests/test_switch.cjs
node tests/test_sources.cjs
node tests/test_es5.cjs
```

- Rebuild `/tmp/fake_ps5` after every page change, because it embeds `page.html`.
- `page.sh` looks for Playwright in `npm root -g`, so it must be installed globally (the image does that). The `.sh` tests aren't executable: run them with `bash`. `test_switch` needs `test_update` to run first.
- `test_es5` feeds the ES5 check ES2015 snippets (`let`, arrows, classes, template strings and more, which `new Function` accepts) and expects each to fail with a line and column, then checks that both scripts in `page.html` pass.
- A pass is `... all ok` with no `BAD`, `ERR`, assertion or sanitizer line. Don't go by the exit code alone.
- **Sizes:** TV 1540 × 700 at `127.0.0.1`, laptop 1300 × 800 at `127.0.0.2`, and phone width 390 px with no sideways scroll on any tab.
- **One run at a time:** the tests use ports 9895, 9021 and 18999, wipe `/tmp/fake` and `/tmp/e2e`, and write screenshots to `/tmp/*.png`.
- **Element ids:** the tests rely on the ids in [Redraws and focus](#redraws-and-focus), the `.box` and `.veil` classes, `aria-selected`, `aria-pressed`, `aria-checked`, and the title `<Tab> · GTA 6 Mod Manager`. A redesign keeps them or updates the tests in the same change.

### On a real PS5

1. `ps5-status`: the console answers and the ELF loader is up.
2. Build with `make` and copy `gta-mod-pack.elf` to `GTA6 MM.elf` at the root.
3. `ps5-send-payload`, only after the owner says yes.
4. Open `127.0.0.1:9895` in the PS5 browser and check the page isn't blank.
5. Walk it with the controller: the D-pad reaches every control, Cross acts on the highlighted one, L1 closes dialogs, Triangle reloads safely, focus is easy to see, and start and stop work with the game open and closed.
6. Pull `/data/gta-mod-pack/start.log` with `ps5-files` and look for errors the page reported.

## 7. Shipping a change

- **Keep a change small.** Visual work (CSS, markup, the icon) ships apart from flow changes, so a TV problem points at one cause.
- **Update in this order:** `page.js` / `page.in.html`, then `build.sh`, then commit `page.html`, then `make`, then the tests, then the PS5 run.
- **Release:** bump the version, add the user-facing changes to the release notes, attach `GTA6 MM.elf`, and add the entry to `versions.json` **with an old-name (`gta6-mod-pack-ps5`) URL** for as long as 3.24 users are expected to update from the page. Point `repo.json` at the same version with a new-name (`gta6-mod-manager-ps5`) URL to the same commit's file; `tests/test_sources.cjs` checks they match. Its `id` (`gta6-mod-manager`) never changes.
- The `ps5-release` skill publishes the release and checks hashes, visibility and tags.

## 8. Planned work

The owner picked these after comparing three flow concepts (see [design.md](design.md)):

- **Two home layouts the user chooses between (built):** *Start first* (#8: Start has focus on open, the list is split into "Before GTA VI" and "After your save loads", reordering sits behind "Change order") and *Launcher* (#12: profile tiles are home, Start reads "Start <profile>", "Customize mods" for the list). Both reuse the same builders (`sw`, `btn`, `modRow`, `line`, `groups`, `profileRow`), ids and actions. The choice is "Home layout" under Look on Settings.
- **Themes (built, #16):** `teal` (Night teal, the default), `neon`, `blue` and `ember`. Themes swap the color custom properties only (the `theme-<name>` class on `<html>`), so no component hardcodes a color. A new theme is a name added to `THEME` in `panel.c` and `THEMES` in `page.js`, and a `.theme-<name>` CSS block; the picker under Look on Settings sends `/look` with the current layout. Values and contrast: design.md § 6.
- **The new look and a tab icon:** an inline SVG data URI replaces `<link rel="icon" href="data:,">`, so the pack needs no new route.
- **Storage (owner's decision, 2026-12-30, built in #12):** the layout and theme are saved once, on the PS5, so the TV and the laptop always match: `layout=` and `theme=` in `settings.txt`, `layout` and `theme` in `/state`, set with `/look`, tested in `test_panel.sh`. Don't use `localStorage` for them: that stays for auto open only.

## 9. Open items

- `test_lost.cjs` needs a host build of GTA Reset (`<reset>`), and the repo has no recipe for it yet.
- The four C unit tests have no recorded commands.
- The "Changing to version" screen (`going`, up to 45 s) also has nothing to focus. It recovers by itself, but it's the same kind of D-pad dead end.
- `prefers-reduced-motion` isn't honored anywhere yet.
- The unproven CSS list is a caution list, not a tested one. Move items to the proven column once they pass on the TV.
