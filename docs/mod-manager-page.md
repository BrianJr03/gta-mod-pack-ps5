# Building one mod manager for the PS5 browser and a laptop

One page can serve both screens, but the TV and the laptop need different controls and different features. This describes GTA 6 Mod Manager as of pack 3.24. Its source is in [`gta-mod-pack/web/`](../gta-mod-pack/web) and [`gta-mod-pack/src/panel.c`](../gta-mod-pack/src/panel.c).

Starting work on the page? Designers read [design.md](design.md), and programmers read [engineering.md](engineering.md).

## UI and UX lessons

**PS5 browser**
- **Design for the D-pad.** It arrives as arrow keys, and Cross as a mouse click. The highlight has to be obvious, and Cross must act on the highlighted item, not where the pointer sits.
- **Leave the browser's own buttons alone.** L1 goes back, so it closes a dialog or returns to the Mods page. Triangle reloads the page, so a reload must not lose anything.
- **Fit one screen.** The browser shows only about 1540 x 700, so all the core mods should be visible without scrolling.
- **Show errors on the page.** The TV gives you no developer tools, so a visible message beats a blank screen.

**Laptop**
- **Don't let hovering change things.** Moving the mouse to the details panel could select another mod, so the page now waits until the mouse rests on a row.
- **Put typing and files here.** Choosing an update file, entering ports and opening tabs automatically are laptop-only.

**Both**
- **Put controls where people look.** Earlier and Later buttons in a side panel were easy to miss. They became arrows on each row, in a list that shows the real start order.
- **Say when the connection is lost.** Old statuses made the page look frozen. Now it says the pack has stopped and reconnects when it's back.
- **Warn, then offer a way back.** Examples are Standard order, Go back, and the notification on how to turn off auto start.

## Technical decisions

**Structure**
- **One page, two addresses.** The pack runs a small web server on port 9895. The TV opens it at `127.0.0.1` and the laptop at the PS5's address, which decides the features that show.
- **No framework.** It's a single page of about 54 KB, with fonts served by the pack.
- **Modern code, old output.** The JavaScript is converted to ES5 and uses `XMLHttpRequest`. An earlier version worked on a laptop but came up empty on the TV. A rewrite with older JavaScript and CSS fixed it, though the exact cause was never found.

**State**
- **The pack holds the real state.** Each page asks for it every second while it is visible, so both screens stay in sync. Mods, order and profiles are saved on the PS5.
- **Auto open is saved per browser,** so the laptop's setting doesn't affect the TV.

**Input**
- **D-pad and mouse modes.** An arrow key turns on D-pad mode, and a clear mouse movement turns it off.
- **Hover delay.** The mouse has to rest on a row for 180 ms before the details panel changes.

**Errors, updates and safety**
- **A separate error reporter.** A tiny script runs before the main one, so failures show on the page and in the log.
- **Updates go through the browser.** It downloads the file from GitHub, and the pack checks its SHA-256 before using it. The previous version is kept.
- **Protected against other websites.** They can't send commands to the pack through your browser. There is no password, so anyone on the home network can open the page.

## What the redesign review found

Found by the designers while reviewing pack 3.24, before the redesign:

- **Nothing stood out.** Coral filled the header, every switch and Start, so the eye had no single place to land. Coral is now kept for Start, focus and "on".
- **The highlight was too thin.** A 0.2rem yellow outline is hard to see from the couch. The new highlight lightens the row, adds a coral ring and a bar on the left, and nudges it right.
- **Start was 9 presses away.** The first press lands on the first mod, then it's down the whole list to the bottom bar. Both new layouts put focus on Start when the page opens.
- **Rows didn't line up.** A row without arrows (ps5debug-NG) shifted its switch. Missing arrows now keep their space.
- **The row and its hint could disagree.** A mod that is switched on but missing from Payload Manager's list showed "On" next to "left out". It needs its own "Missing" state.
- **Invisible controls trap the D-pad.** It skips only elements removed from the layout, so a control hidden with `visibility` or `opacity` still takes focus while unseen.
- **Leaving for a mod's page is a dead end on the TV.** "Open page" replaces the manager in the same tab, and only L1 brings it back. The page should say so.

## Testing

Test on a real PS5. The blank TV screen never showed up in tests on a computer. The computer tests and the PS5 checklist are in [engineering.md](engineering.md#6-testing).
