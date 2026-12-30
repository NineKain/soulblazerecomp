# Soul Blazer Recomp

A native recompilation of **Soul Blazer** (USA), built on
[snesrecomp](https://github.com/RetroPortingToolKit/snesrecomp).

Native Linux and Windows port with **true widescreen** (real extra picture on
the sides, no stretching), 60 fps, gamepad support, a pixel-art settings menu
(Insert), a subtle CRT filter and a launcher.

> **You must legally own a copy of the game.** No ROM data is distributed with
> this project, in the repository or in any release. The recompiled C is
> generated locally from your own copy and is never committed.

## Status

Version 1.1.5. See `CHANGELOG.md` for what changed in each release.

**Widescreen.** In scrolling maps the picture is extended with real map data
on both sides (up to 2:1), the hero stays centred except at true map edges,
the HUD sits in the corners, actors are drawn in the margins, and dialogue
boxes stay centred. The extra columns and rows are checked every frame against
the game's own map data and block table, and any stale tile is rewritten, so
the margins stay correct after vertical scrolling, screen transitions, map
entries and loading a save state. The translucent mist layer repeats every
512 px, so very wide views can show a seam in its cloud shapes; that is how
the original layer is built. Fixed single-screen rooms (Heaven, shops) and menus stay
4:3 with black bars, so nothing is stretched or cut.

**Quality of life.** Text speed (normal / fast / fastest / instant), an
"A=OK B=CANCEL" option (A confirms and B cancels in menus and dialogue; the
sword stays on B in play), a subtle CRT filter, save states, turbo and rewind,
and optional MSU-1 music (below).

**Tested and not tested.** Tested on Linux: the boot/title/intro flow, many
scrolling areas (grass/river, cliffs, swamp, wooden bridge and pier, mine,
waterfall) walked in all four directions, Heaven, NPC dialogue, the Select and
settings menus, save states, and MSU-1 track selection and restart after a
state load (by status, not by ear). **Not tested:** boss fights, a live
map-to-map entry transition, a full playthrough, hearing the MSU-1 audio, a
physical stick's deadzone, and the Windows build on real hardware (it is
cross-compiled and boots the same code, but nobody has run it yet). If you hit
a glitch, a save state from just before it is the most useful report.

## ROM identity

This project targets the **Soul Blazer Relocalization v1.1** patched ROM (see
Credits), not the stock US release.

| | |
|---|---|
| File | `Soul_Blazer_Relocalization_v1.1.sfc` |
| Mapping | lorom |
| Region | USA (North America) |
| Size | 1 MiB |
| CRC32 | `9924615a` |
| SHA-256 | `9c5faaf32d5ba6f1832fd0b7edc065624e45c2c5796b116382493c4be7940820` |

`tools/regen.sh` refuses to run against anything else, so a mismatched
revision fails immediately instead of producing subtly wrong output.

## Credits

- **Soul Blazer** is a game by Quintet, published by Enix. All rights belong to
  their owners; no game data is distributed here.
- **Soul Blazer Relocalization** (the patched ROM this port targets) is a fan
  project by **Ballz, ChronoMoogle and Lightbulbsun**. This port is not
  affiliated with them; it only reads the ROM you supply.
- Built on **snesrecomp** and **recomp-ui** (see `snesrecomp/LICENSE`,
  `snesrecomp/THIRD_PARTY_ATTRIBUTION.md` and `THIRD_PARTY_ATTRIBUTION.txt`).
- Launcher art and icon are original works made for this project.

## Build

```sh
git submodule update --init --recursive
bash tools/regen.sh --rom /path/to/Soul_Blazer_Relocalization_v1.1.sfc
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

The ROM does not have to live in the repository — keeping it on your own
drive is the better habit, and `SNESRECOMP_ROM` sets the path once for a
shell. Without either, `tools/regen.sh` finds `Soul_Blazer_Relocalization_v1.1.sfc` at the repo root,
then the path the setup wizard recorded in `rom.cfg`; `.gitignore` blocks
both from ever being committed.

`tools/regen.sh` verifies the ROM, generates `src/gen/*.c`, and re-syncs
`recomp/funcs.h`. Re-run it whenever you change anything under `recomp/`.

## Run

```sh
./build/SoulBlazerSNESRecomp                     # launcher picks the ROM
./build/SoulBlazerSNESRecomp /path/to/Soul_Blazer_Relocalization_v1.1.sfc # or name it and skip the launcher
```

With no ROM on the command line the build opens the recomp-ui launcher: a ROM
picker with a verification badge, plus display / audio / input settings. Your
choice is cached in `rom.cfg` beside the executable, so the next launch opens
on it and "Skip launcher on boot" makes it immediate. If the launcher is not
built in (`--no-recomp-ui`), the host falls back to a native file picker.

Either way the ROM is checked against the digests above before anything boots
— a dump that could not have produced this build is refused at the door rather
than mis-executing ten frames in.

## Layout

| Path | What lives there |
|---|---|
| `recomp/` | Analysis input: `bank*.cfg`, `symbols.toml`, generated `funcs.h` |
| `rom_identity.txt` | ROM digests — read by the build, `tools/regen.sh` and CI |
| `src/` | Host code you own: `main.c`, `game_rtl.c` |
| `src/gen/` | Generated C. Never committed — regenerate locally |
| `snesrecomp/` | Framework submodule (owns `lib/recomp-net`, `lib/retcomm-rbengine`) |
| `tools/` | `regen.sh` — the ROM → C pipeline |
| `scripts/` | `make_dist.sh` — player-facing Linux tarball and Windows zip |
| `framework_pins.txt` | Exact framework commits this project was scaffolded against |

## MSU-1 music
Put the pack's `sb_msu1-<N>.pcm` files next to the game executable (or the ROM, or an `msu1/` folder beside either). Tracks missing from the pack fall back to the original music. Port of the logic from Conn's Soul Blazer MSU-1 patch (https://www.zeldix.net/t1665-soul-blazer-msu1); the pack and its music belong to their authors and are not included. Loading a save state restarts the track for the restored song. Not yet checked by ear, see CHANGELOG 1.1.0 and 1.1.4.

## Controls and settings

Keyboard bindings live in `keybinds.ini`; Insert (or the pad's Guide button) opens the settings menu.
Settings include aspect ratio, widescreen options (black edges, actors in margins, HUD corners), volume, text speed, the A/B swap, stick deadzone, CRT filter and rebinding. Settings are stored in `sb_menu.ini` next to the executable.

## Multiplayer

Single player.

## License

This project's own source is under the PolyForm Noncommercial License (see `LICENSE`). The framework
carries its own terms — see `snesrecomp/LICENSE` and
`snesrecomp/THIRD_PARTY_ATTRIBUTION.md`. Neither covers the game data, which
is not distributed here.
