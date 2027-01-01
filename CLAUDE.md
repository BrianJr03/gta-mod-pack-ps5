# GTA 6 Mod Manager (PS5)

One PS5 payload, `GTA6 MM.elf` (`GTA Mod Pack.elf` up to 3.24), that starts the GTA VI mods in order and serves the GTA 6 Mod Manager page on port 9895, for the PS5 browser (`127.0.0.1`) and a computer on the home network (the PS5's IP).

- Designers: [docs/design.md](docs/design.md). Programmers: [docs/engineering.md](docs/engineering.md). Read the matching one before changing `gta-mod-pack/`.
- The product is called **GTA 6 Mod Manager** wherever people read it; the file is abbreviated to **`GTA6 MM.elf`** from 3.25 on. `is_ours()` must keep recognizing both `GTA6 MM.elf` and the old `GTA Mod Pack.elf` (users' existing entries). `/data/gta-mod-pack/` and the strings in `src/reset.c:20` keep their names (engineering.md, "Names that must not change").
- `versions.json` entries keep **old-name URLs** (`.../gta6-mod-pack-ps5/...`): released 3.24 pages accept only that prefix. Never create a repo named `gta6-mod-pack-ps5` or `gta-mod-pack-ps5`.
- After any change to `web/page.js` or `web/page.in.html`, run `web/build.sh` and commit the rebuilt `page.html` with it.
- PS5 browser: ES5 output, `XMLHttpRequest`, no polyfills, and only the CSS proven on the TV (engineering.md, "PS5 browser limits"). Keep `page.html` under 64 KB.

## Squad

- Board: **#8** "GTA 6 Mod Manager" (owner `BrianJr03`), https://github.com/users/BrianJr03/projects/8.
- Base branch: `main`, with PRs for squad work.
- Build + test: `gta-mod-pack/tests/docker.sh` (Docker Desktop must be running; ask the user to start it if not). It rebuilds `page.html`, builds the fake PS5 and runs every test. `docker.sh serve` runs the fake PS5 on port 9895 to try by hand. Report each test as passed, failed or skipped; if one fails on a branch, run it on `main` too.
- Builds: the ELF needs `PS5_PAYLOAD_SDK` (2026-12-17 or newer); if it isn't set, say so instead of building.
- Verification: every page change is checked on the real PS5 by the user (couch view, D-pad walk-through, no blank screen). Use `ps5-status` first; send a payload with `ps5-send-payload` only after the user says yes. Give the user the checklist from engineering.md § On a real PS5.
- Angle tweaks: Aloy covers D-pad focus and the PS5 browser engine; Peach and Talanah design for both the TV (1540 x 700) and the laptop.

## Release

- Ships from: `main`.
- Cut: the global `ps5-release` skill ("release ps5 mod"): tag `v<VERSION>`, title `GTA 6 Mod Manager <VERSION>`, asset `GTA6 MM.elf` from the top of `main`, SHA-256 in the notes.
- Version: `#define VERSION` in `gta-mod-pack/src/panel.h`. Bump it, rebuild the ELF, commit `GTA6 MM.elf` at the repo root (leave the old `GTA Mod Pack.elf` there for existing links), and add the entry to `versions.json` with `version`, `size`, `sha256`, an old-name `url` to that commit's file, and `notes`. Then point `repo.json` (Payload Manager's source) at the same version: `version`, `checksum`, `last_update`, and a **new-name** `url` to the same commit's file. `tests/test_sources.cjs` checks that the two match. Keep its `id`, `gta6-mod-manager`, forever: Autoload and Favorites follow it.
- GTA Reset (standalone, for a hung manager): its own Payload Manager source `gta-reset.json` (id `gta-reset` forever) and its own tags (`gta-reset-v<version>`). It builds the pack's `src/reset.c`; whenever that, `reset.h` or `reset_ps5.c` changes, bump `VERSION` in `gta-reset/src/main.c`, add the line to `gta-reset/versions.txt`, rebuild, commit `GTA Reset.elf` at the root, then point `gta-reset.json` at that commit (engineering.md, "One reset"). `test_sources.cjs` enforces it.
- Hotfix: not set up (ship a new version: a page that has 3.21 or newer updates itself from `versions.json`).
- Install: the user tests on the PS5; `ps5-send-payload` with their yes, or the page's Updates tab once released.

## Release notes

- No release-notes file. The notes are the GitHub release body, written with the `release-notes` skill, ending with `SHA-256: <hash>` and, when the user confirmed it on a PS5, a line saying so.
- `versions.json` `notes` is a list of short lines for the same version, shown on the page's Updates tab.
- Version source: `VERSION` in `gta-mod-pack/src/panel.h`; the tag `v<VERSION>` matches it.
