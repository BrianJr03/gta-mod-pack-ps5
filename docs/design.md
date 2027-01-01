# GTA 6 Mod Manager: design guide

Everything a designer needs to work on the GTA 6 Mod Manager page: who uses it and where, the look, the components, the flows, and the limits of the PS5 browser. The code-level detail behind each rule is in [engineering.md](engineering.md). How the page came to be is in [mod-manager-page.md](mod-manager-page.md).

**Contents:** [1. Who and where](#1-who-and-where) · [2. Principles](#2-principles) · [3. The look](#3-the-look) · [4. Components](#4-components) · [5. Flows](#5-flows) · [6. Themes](#6-themes) · [7. Limits to design within](#7-limits-to-design-within) · [8. Handing off and checking](#8-handing-off-and-checking)

## 1. Who and where

The page runs inside the pack on the PS5 and is opened in two places. Every screen is designed for both.

| | TV (PS5 browser) | Laptop (computer on the home network) |
|---|---|---|
| Address | `127.0.0.1:9895` | `<PS5's IP>:9895` |
| Viewport | about **1540 × 700**, from the couch | 1280 to 1440 wide, down to phone width (390 px) |
| Input | D-pad (arrow keys), Cross (a click), L1 (back), Triangle (reload) | mouse and keyboard |
| Tab bar | none, so the tab icon doesn't show | yes |
| Gets | the core: switches, order, profiles, Start, Status | everything, plus ports, installing from a file, auto open |

The core job: **open the page, press Start, play.** Everything else is secondary.

## 2. Principles

From Peach (UI) and Talanah (UX), learned on 3.16 to 3.24:

- **Focus is the hero on the TV.** The highlighted item must be the most obvious thing on screen from across the room. Cross acts on the highlighted item, never on where the pointer sits.
- **One screen on the TV.** The core controls fit in 1540 × 700 without scrolling.
- **Fewest presses to the goal.** Start is the first thing focused. Anything that adds presses before Start has to earn it.
- **Controls where people look.** Put an action on the thing it changes (on the row, not in a side panel).
- **One accent, used with meaning.** Coral marks only the primary action, focus and "on". Everything else is neutral.
- **Values over labels.** A switch already shows "on"; don't repeat it in words next to it.
- **Hover never changes things.** On the laptop the details panel follows a row only after the pointer rests on it for 180 ms.
- **No dead ends.** Every state says what happened and what to do next: loading, empty, error, connection lost, done.
- **Warn, then offer a way back.** Risky actions get a warning and an undo or reset (Standard order, Go back, how to turn off auto start).
- **Show errors on the page.** The TV has no developer tools, so a visible message beats a blank screen.
- **End on a high.** Starting mods ends with a clear "done, go play" moment, not a list that just stops.

## 3. The look

Night blue-teal surfaces with one coral accent, in Barlow and Barlow Condensed (already served by the pack). This is the default theme, Night teal. All of it lives as CSS custom properties in `gta-mod-pack/web/page.in.html`: the colors in `:root,.theme-teal`, everything else on `:root`. Components use only these tokens, which is also what makes [themes](#6-themes) possible.

### Color

| Token | Value | Use |
|---|---|---|
| `--bg` | `#071a20` | page background |
| `--surface` | `#0c252d` | header, bottom bar, panels |
| `--raised` | `#13333c` | rows, buttons |
| `--high` | `#1d4652` | focused or selected row |
| `--line` | `#28535e` | borders, dividers |
| `--text` | `#f5efe4` | text |
| `--soft` | `#a3c3c4` | hints, labels, off state |
| `--accent` | `#ff6f61` | Start, focus ring, "on" switch, active tab |
| `--accent-ink` | `#2a0805` | text and icons on the accent |
| `--ok` | `#4fd18b` | running |
| `--warn` | `#ffc24d` | reconnecting, the "GTA VI opens" divider |
| `--bad` | `#ff8f8f` | failed step, errors |
| `--bad-bg` | `#3b1d22` | tint behind an error line or failed step |
| `--focus` | `var(--accent)` | the focus ring (dialogs set it dark locally) |
| `--paper`, `--paper-ink`, `--paper-raised` | `#f5efe4`, `#071a20`, `#e1dacd` | the light dialog |

Spacing, radius, ring width and motion are tokens on `:root` too (`--sp-*`, `--r-*`, `--ring`). Only the theme blocks and the tab icon hold raw hex. `<meta name="theme-color">` starts as Night teal's `--surface` and the script sets it to the current theme's.

Contrast: text at least 4.5:1, UI parts (switches, focus ring) at least 3:1. State is never shown by color alone: pair it with an icon or a word.

### Type

Four sizes and two weights. Sizes at the TV's 1540 px width; in code they're `rem` on the existing `clamp()` root.

| Token | Size | Font, weight | Use |
|---|---|---|---|
| `--fs-title` | 34 px | Barlow Condensed 700 | details heading |
| `--fs-lg` | 26 px | Barlow Condensed 700 | page title "GTA 6 Mod Manager", Start label |
| `--fs-md` | 18 px | Barlow 600 | mod names, buttons |
| `--fs-sm` | 14 px | Barlow 500 to 600 | hints, labels, key caps |

### Space, shape, depth, motion

- **Spacing:** a 4/8 scale, `--sp-1` (4) to `--sp-6` (32). Related items sit close; groups get clearly more space between them than inside them.
- **Radius:** `--r-sm` 6 px (key caps), `--r-md` 10 px (rows, buttons), 14 px (panels), `--r-pill` (status pill).
- **Elevation:** soft, tinted toward the surface, never gray on color.
- **Motion:** `--t-fast` 120 ms, `--t-med` 200 ms. Animate only `transform` and `opacity`. Turn transitions off under `prefers-reduced-motion`, and keep even full motion under 200 ms, because the PS5 may ignore that setting.

### The tab icon

An original mark: a coral rounded tile with a dark "M" and a chevron, drawn as inline SVG and served as a data URI favicon, with `<meta name="theme-color">`. No Rockstar or GTA logo styling (no Pricedown-style lettering, no "VI" mark). It shows on the laptop. The PS5 browser has no tab bar.

## 4. Components

| Component | Spec |
|---|---|
| **Header** | Slim `--surface` bar with the icon, "GTA 6 Mod Manager", a status pill (dot plus text: "Nothing running", "Running 8", "Reconnecting…") and the tabs as text with a 3 px coral underline on the active one. |
| **Mod row** | Fixed grid so every row lines up: index · name and hint · switch, plus the Earlier/Later segment in Change order. One focus stop per row (the switch), plus "Open page" while a mod with a web page runs. The name is `--fs-md` and the hint is muted `--fs-sm`. An off mod drops to about 55% opacity. In Change order a pinned mod (ps5debug-NG, needed by Malice Menu) shows a lock and "Pinned" in the arrow column, so its switch stays aligned. |
| **Earlier/Later** | One joined two-button segment, 48 × 48 px each, shown only after "Change order" (not rendered at all otherwise, so the D-pad can't land on them). An arrow that can't move is disabled and hidden but keeps its space, so columns don't shift. |
| **Group headings** | "Before GTA VI" and "After your save loads", in the `h3` label style, split the list at the moment the game opens (they replace the old "GTA VI opens" divider). "Change order" and "Add a mod" sit at the right of the first heading. An empty group says "None". |
| **Details panel** | `--surface` card: name, what it does, made by, open with, when it starts, a GitHub link (laptop only). |
| **Start** | The one coral button: 54 px tall at the left of the bottom bar, alone there (Start by itself moved to Settings). Loading and done states; after success, one short check-mark fade. |
| **Profiles** | Pill buttons, `aria-pressed` for the active one, plus "Save as profile". In *Start first* they sit beside the list, above the details panel, so the list fits the TV. In *Launcher* they become big tiles. |
| **Profile tile** | Launcher only. The name at `--fs-lg`, then "8 mods" (with a check and "Selected" on the pressed one), then the mods in their start order. The pressed tile is light (`--text` background). On the TV, while 4 or fewer profiles exist, tiles are 17rem tall and list one mod per line at `--fs-md`; with more they wrap to two rows and the names run on one line, separated by " · ". |
| **Theme button** | A `.btn` with a round chip that shows the theme's own `--accent` inside its `--bg`, drawn from that theme's tokens (the chip carries the `theme-<name>` class). |
| **Key hints** | TV only: caps for "D-pad move", "Cross choose", "L1 back". |
| **Banners** | Reconnecting: an amber strip under the header with text and a spinner. Failed: a danger tint with an icon. |
| **"Computer only" badge** | Marks laptop-only controls (port field, update from a file, auto open). |

### D-pad focus

On `.pad :focus` and `:focus-visible`: the row goes to `--high`, gets a 3 px `--accent` ring drawn with `box-shadow` (it follows the radius on old WebKit, unlike `outline`) and a 6 px accent bar on the left edge, and moves `translateX(4px)`. There's no layout shift. Buttons in the details panel and dialogs get the same ring. On a light dialog the ring uses `--paper-ink`. Launcher tiles and Customize mods get a thicker ring (`--ring2`), go to `--high` (the pressed tile stays light) and lift 4 px.

The ring is a `box-shadow`, so a control that needs an outline of its own draws it with `border` (Add a mod, the dashed "+ New profile" tile), never with another `box-shadow`: an id rule with a `box-shadow` beats `.pad :focus` and the ring disappears (#17).

### States to design

Loading, empty (with a next action), error, connection lost and reconnecting, "Missing", running, failed, done. Every state also has a focus target for the D-pad.

**Missing (built, #22).** An added mod whose file is gone, or that left Payload Manager's list. Its row shows a cross icon and "Missing" in `--bad` where "On" or "Off" would be, the hint says why ("Its file is gone, so it is left out"), and the switch reads off with `aria-disabled`. The row stays a focus stop: Cross on it only shows its details. The details panel has a danger line with the same icon, where the file was, how to fix it (put the .elf back in Payload Manager; on the TV also "on a computer"), and Remove on both screens. Start ("Start 3 mods") and the Launcher tiles ("8 mods" and the names) count it out, and Status shows "File missing" for it after a run. The pack's own mods that aren't in the list (ViceTuner, Leonida) keep their old hint.

**ViceTuner or VI.QSSR (built, #34).** ViceTuner stops VI.QSSR, so while both are there their switches act like radio buttons: switching one on switches the other off, and both may be off. The first time the PS5 sees both on, it switches ViceTuner off. The hints say why, in the row's usual muted `--fs-sm`: ViceTuner "Off, because VI.QSSR is on. ViceTuner stops QSSR.", VI.QSSR "On, so ViceTuner stays off" or "Off, because ViceTuner is on. ViceTuner stops QSSR." No new control or focus stop. The Launcher's "Everything" tile leaves ViceTuner out. When QSSR is on but ViceTuner still runs from before (Stop doesn't end it), a `.say` banner on Mods, in both layouts: "ViceTuner is still running, so VI.QSSR can't work yet. Stopping the mods doesn't end ViceTuner: Restart the PS5, then start the mods." Always "Restart", never "Rest Mode".

## 5. Flows

Three concepts were compared side by side, each with a TV and a laptop screen. **A · Refresh** (today's layout, restyled: 9 presses to Start) gave the look. **B and C both ship, and the user chooses their home layout in Settings.** They share the rows, switches, actions and ids. Only the arrangement and the starting focus differ.

### Start first

Start is one press away, and everything else is out of the way.

1. Open the page. Start already has focus (0 presses).
2. Press Cross. To change a mod first, press Up into the list, which is split into **Before GTA VI** and **After your save loads**, one focus stop (the switch) per row.
3. Status says "Now open GTA VI and load your save."
4. Load the save. Status ends with "All 8 running. Have fun."

"Change order" shows the Earlier/Later arrows and its warning once. "Add a mod" sits next to it. "Start by itself" and Reset (under Troubleshooting) move to Settings, away from Start and Stop. On the laptop each tab has its own link (`#status`) and the page title follows it ("Status · GTA 6 Mod Manager").

**As built (#8), the only layout for now:**

- Starting focus is Start, on every open and after the stopped screen recovers. With nothing focused, any arrow goes back to Start. Up from Start reaches the last row, then Up walks the rows to Change order and the tabs; Up into the tabs lands on the open one.
- The warning comes the first time Change order is pressed in a visit (a reload asks again). Cancel leaves the list as it was. While the arrows show, the button reads "Done"; Done, L1 and Escape all end it, and so does changing tab. The "Standard order" banner stays the way back.
- Settings: **Starting** (the Start by itself switch, with a note that the PS5 says how to turn it off each time) and **Pages of the mods** on the left; **Troubleshooting** (Reset, with what it does) above VIModLoader on the right. Status keeps a one-line pointer to Reset in Settings.
- The TV ignores the `#tab` link and opens as always, because Triangle reloads and it has no address bar.

*Pros:* fastest start, a calm list, a clear ending. *Cons:* reordering is one step deeper, and Start by itself moves.

### Launcher

Profiles are home. Pick a setup, then play.

1. Open the page. Profile tiles show (Everything, Only Replay and Sliders, the user's own, "+ New profile"), with the last used one highlighted.
2. Focus starts on "Start <profile>" (0 presses). For another profile, Left/Right then Cross on its tile (2 presses).
3. Press Cross on Start. Status shows each mod loading, then "Have fun."

"Customize mods" opens the full list with switches and order. A strip at the bottom shows the last run. On the laptop, the tiles sit in a grid at left and the selected profile's editable list at right, with the Updates card below the tiles.

**As built (#12):**

- Settings has **Look** at the top of the right panel, with **Home layout**: two buttons, "Start first" and "Launcher", the current one pressed, and **Theme** under it (see [Themes](#6-themes)). The choice is saved on the PS5, so the other screen changes within a second. The VIModLoader note moved to the left column, under Pages of the mods, so the panel fits the TV.
- Home: a "Profiles" label over the profiles as big tiles (name, number of mods and the mods themselves, see [Profile tile](#4-components)), the one whose mods are on now pressed with "Selected", then a dashed "+ New profile" tile ("Keeps the mods that are on now"; gone once 8 are saved). Under them, in one band: "Customize mods" (with "Switch them one by one, or change the order") at left, above Start, and a "Last run" card at right (the profile's name as the value, plus the status while mods run). It all fits 1540 × 700 with no scrolling (polished in #12).
- Start in the bar reads "Start <profile>" (the number of mods when no profile matches) and has the focus on open. Left or Right from Start goes to the tile beside the current one; Cross on it picks it and puts the focus back on Start. So another profile is 2 presses, plus Cross on Start.
- "Customize mods" shows the Start first list, profiles and details, with "Back to profiles" beside "Change order". L1 closes a dialog, then ends Change order, then Customize, and only then leaves. Escape does the same. Another tab also ends Customize.
- Laptop: the tiles and an Updates card ("Open Updates") at left, the list with its switches, Change order and Add a mod at right.

*Pros:* simplest for casual players, and it makes profiles a real feature. *Cons:* changing one mod is a level deeper, and it's the bigger rebuild.

### What both keep

- The D-pad and mouse mode switch, the 180 ms hover delay, the connection-lost screen, dialogs that open on a safe button, and warn-then-undo.
- L1 closes a dialog, then returns home. Triangle reloads without losing anything.
- Laptop-only: ports, installing from a file, auto open, GitHub links.

## 6. Themes

The night teal look above is the default theme. A theme is a set of values for the [color tokens](#color) only, applied with one class on `<html>`. Components never hardcode a color, so a new theme is one block of CSS.

**Built (#16):** four themes, picked under Settings > Look > Theme (ids `th-<name>`, `aria-pressed` on the current one). Cross applies it at once on that screen, and the other screen follows within a second.

| Token | Night teal (`teal`) | Neon (`neon`) | Deep blue (`blue`) | Ember (`ember`) |
|---|---|---|---|---|
| `--bg` | `#071a20` | `#120a1d` | `#070f1f` | `#16110d` |
| `--surface` | `#0c252d` | `#1b102b` | `#0c172d` | `#201914` |
| `--raised` | `#13333c` | `#28183d` | `#14223c` | `#2d241c` |
| `--high` | `#1d4652` | `#3a2356` | `#1f3354` | `#40332a` |
| `--line` | `#28535e` | `#4b3168` | `#2b4266` | `#524337` |
| `--text`, `--paper` | `#f5efe4` | `#f8eefb` | `#eef3fb` | `#f7efe5` |
| `--soft` | `#a3c3c4` | `#c7b3dc` | `#a9bbd6` | `#c6b7a5` |
| `--accent` | `#ff6f61` coral | `#ff5cab` pink | `#4fc3ff` sky | `#ff9a3c` orange |
| `--accent-ink` | `#2a0805` | `#2e0419` | `#021a2b` | `#2b1500` |
| `--bad-bg` | `#3b1d22` | `#3e1630` | `#361a26` | `#3c1d18` |
| `--paper-ink` | `#071a20` | `#120a1d` | `#070f1f` | `#16110d` |
| `--paper-raised` | `#e1dacd` | `#e6d8ee` | `#d9e2ef` | `#e6dbcd` |
| `--veil` | `rgba(3,12,15,.86)` | `rgba(10,4,16,.86)` | `rgba(3,7,15,.86)` | `rgba(12,8,5,.86)` |

`--ok`, `--warn` and `--bad` keep their meaning in every theme and their Night teal values, except Ember's `--warn`, `#ffe066`, a yellow that stays apart from its orange accent.

Contrast (WCAG ratio, needed in brackets):

| Check | teal | neon | blue | ember |
|---|---|---|---|---|
| Text on the page, a row, a focused row (4.5) | 8.95 | 11.97 | 11.36 | 10.69 |
| Muted text, lowest case: on a focused row (4.5) | 5.44 | 7.02 | 6.49 | 6.21 |
| Text on the accent (Start) (4.5) | 6.78 | 6.42 | 8.93 | 8.21 |
| Running and error text on a row (4.5) | 6.11 | 7.43 | 7.23 | 6.94 |
| Ring on a focused row (accent on `--high`) (3) | 3.76 | 4.74 | 6.38 | 5.76 |
| Ring around rows, tiles, buttons (accent on `--bg`) (3) | 6.54 | 6.78 | 9.65 | 8.87 |
| Ring in the bar and panels (accent on `--surface`) (3) | 5.84 | 6.38 | 9.00 | 8.21 |
| Start's ring in the bar (`--text` on `--surface`) (3) | 13.92 | 16.11 | 16.03 | 15.23 |
| Start's ring gap against the accent button (3) | 6.54 | 6.78 | 9.65 | 8.87 |
| Light dialog: text and ring (`--paper-ink`), lowest (4.5) | 12.83 | 14.19 | 14.65 | 13.73 |
| Switch on (accent on `--bg`) (3) | 6.54 | 6.78 | 9.65 | 8.87 |

- Each theme keeps one accent for Start, focus and "on", with a contrasting `--accent-ink`.
- A new theme: a `.theme-<name>` block after `:root,.theme-teal` in `page.in.html`, the name in `THEME` in `panel.c` (keep `teal` first) and in `THEMES` in `page.js`, and its numbers in the table above. Check text at 4.5:1, the focus ring at 3:1 against the row it sits on, and the ring on both dark surfaces and the light dialog.
- The layout and theme choice are saved once, on the PS5 (owner's decision, 2026-12-30), so the TV and the laptop always match. Only auto open stays per browser. See [engineering.md § Planned work](engineering.md#8-planned-work).

## 7. Limits to design within

The PS5 browser is an old engine, and one version once showed a blank TV screen. Design within what already works.

- **CSS that is safe:** custom properties, flex and grid with `gap`, `clamp()`, `position:sticky`, `:focus-visible`. **Don't design on:** `:has()`, container queries, nesting, `color-mix()`, `backdrop-filter`, `aspect-ratio`, `inset`, `dvh`. The full list is in [engineering.md § PS5 browser limits](engineering.md#ps5-browser-limits).
- **No outside fonts, images or CDNs.** Barlow is served by the pack. Icons are inline SVG.
- **Size:** the whole page stays under 64 KB, so no raster images beyond a tiny inline icon.
- **Hiding things:** a control the D-pad can't see must be removed (`display:none`), never just made invisible (`visibility`, `opacity`), or the D-pad lands on it unseen. Never make a control `position:fixed`.
- **Ids and hooks:** every control needs a stable id and a `data-a` action. Keep the ids listed in [engineering.md § Redraws and focus](engineering.md#redraws-and-focus), or change the tests with the design.
- **Targets:** at least 48 px on the TV, 44 px on touch.
- **Words:** American English, no em dashes, short labels, verbs on buttons ("Start 8 mods", "Change order").

## 8. Handing off and checking

1. Mock the TV at 1540 × 700 and the laptop at 1280 × 800 (the tests use 1300 × 800), plus a check at 390 px.
2. Draw the D-pad focus on the screen, and list the starting focus and where each direction goes from it.
3. Name the tokens you used, and any new token with its value and contrast.
4. List every state you designed.
5. After the build, look at screenshots from the tests (TV, laptop, phone width), then on the real PS5 from the couch: is focus obvious, does the core fit without scrolling, can you reach everything with the D-pad, and does nothing look blank?
