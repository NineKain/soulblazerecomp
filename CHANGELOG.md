# Changelog

## 1.0.0 (2026-12-01)

First stable release. Native Windows/Linux recomp of Soul Blazer (SNES, USA) with true widescreen: extended terrain and backdrop, actors drawn and spawned across the whole wide view, player kept centred, HUD floating in the corners, 4:3 for map/story/boss-arena screens, widescreen pause, black non-widescreen areas, original launcher art, subtle CRT filter, save states and rewind.
Known limits: Windows build untested on real hardware; BG2 backdrop is mirrored in the margins; at extreme widths a few enemies can pop in near the edge (the game has only 8 enemy slots).

## 0.4.4 (2026-12-01)

- **Fixed: enemies and other actors were only drawn inside the original 4:3 area, so they "came out of nowhere" at its edge.** The hooks that widen the sprite cull and the actor spawn/despawn windows compared the CPU address without masking the LoROM $80 mirror bit, so they never matched and the original 4:3 windows stayed in force. In testing, 0% of enemies in the right margin had a sprite before; after, 100% do. The despawn window was also being treated as the spawn window.

## 0.4.3 (2026-12-01)

- The widened actor-spawn and sprite-cull windows now apply only during gameplay/pause. On the world map, story and title screens the original game code runs untouched. (Reported: garbled world map; not yet reproduced, so this is a precaution, not a confirmed fix.)

## 0.4.2 (2026-11-29)

- Launcher art and icon redrawn as SNES-style pixel art (dithered sky, sea, scallop shell, flowers, hills), still fully original.

## 0.4.1 (2026-11-29)

- New launcher box art, brand tile and app icon: an original seaside scene (scallop shell, pinwheel flowers, rolling hills). No game sprites or characters.

## 0.4.0 (2026-11-29)

- **Actors no longer pop in or out inside the widescreen picture.** The game activates and deactivates level objects ($02:880D / $02:8834) in a window only ~32 px wider than the 4:3 screen. That window is now widened by the live left/right margins, so enemies and items appear outside the frame edge. Note the game has only 8 level-object slots, so on very wide screens a late object may wait for a free slot.
- **The pause screen is now widescreen.** The pause state toggles between two marker values ($06 = $E0AA / $E1AA) that were treated as "not gameplay", dropping the picture to 4:3. While paused the view is centred (the PAUSED text is native-placed) and the bottom HUD band no longer clips the text.

## 0.3.3 (2026-11-29)

- Fixed: a one-pixel-wide red line down the right edge when the level showed its full 256 px margin on one side (the mirrored backdrop read a stale column). Each side is now capped at 255 px.
- Checked at the level's left and right limits: the picture fills the frame with no black, and Soul Blazer moves off-centre instead.

## 0.3.2 (2026-11-29)

- Fixed: after a death or respawn the picture dropped to 4:3 for several frames while the level map was re-matched. The match is now kept while the level is unchanged, and dropped quickly (3 frames) if the map really changes.
- Checked: Soul Blazer stays centred while walking at 16:9, 21:9 and the 512 px cap (wider windows are pillarboxed); the story/map screens correctly stay 4:3.

## 0.3.1 (2026-11-29)

- **Soul Blazer is now kept at the horizontal centre of the widescreen frame.** The game's own camera leaves him about 40% across the 4:3 screen, so a symmetric margin split put him right of centre. The left/right margins are now divided to follow him, within what the level can show on each side (near level edges he moves off-centre rather than showing black).

## 0.3.0 (2026-11-28)

- **Boss/arena rooms are widescreen too.** Rooms with a locked camera, and levels whose terrain map can't be matched, use the room's own tiles: the floor continues sideways, the HUD (including boss bars) sits in the corners, and actors appear in the margins. Only the floor is extended, so room walls and decorations are not stretched.
- Fixed: a level whose map could not be matched could show a black strip beside a 4:3 picture instead of a centred one.

## 0.2.0 (2026-11-28)

- **Widescreen now works in every level checked** (about 20 level ids tried, including the monochrome set and the town/rock levels), not just level 1. Each level keeps its terrain map in RAM with its own row width and offset; the port now detects these by matching the map against what BG1 shows, so the margins always show the real level.
- Pause, title cards, boss/arena rooms (camera locked outside the scrolling range) and any screen whose map can't be matched keep the authentic centred 4:3 picture.
- Known: the sea/sky backdrop (BG2) is mirrored in the margins, so distant scenery such as islands can appear duplicated.

## 0.1.1 (2026-11-28)

- Widescreen terrain is now verified against the game every frame. Level 1 (and any level whose WRAM map matches what BG1 shows) is widescreen as before. Levels that stream their terrain from elsewhere (checked: three other levels) previously showed wrong tiles in the margins; they now fall back to the authentic centred 4:3 picture with black sides instead of garbage.
- Known limit: so far only the first level is widescreen. The other levels build their terrain from compressed ROM data that is not kept in RAM, so the margins need a different source (see ROADMAP.md).

## 0.1.0 (2026-11-28)

First release. Native Linux and Windows recompilation of Soul Blazer (USA).

- **True widescreen, no stretching.** The PPU renders real extra columns on each side (up to a 512 px frame, i.e. 21:9). Terrain in the margins is read from the game's own level map, so hills, ground and slopes continue seamlessly; the sea/sky backdrop is mirrored; the view anchor slides at level edges so the margin is always real level.
- **Actors in the margins.** Enemies, pickups and objects are drawn in the widened area (the sprite builder's cull window follows the live margin) instead of popping at the 4:3 edge.
- **HUD pinned to the frame corners:** score and health bar bottom/top left, lives on the right, snail icon centred.
- Title, cutscenes, world map and pause keep the authentic centred 4:3 picture with black sides.
- 60 fps, gamepad, Insert-key pixel-art settings menu (video, aspect Auto/4:3/16:9/16:10/21:9, widescreen options, volume, key and pad rebinding), CRT filter with adjustable submenu, pause on focus loss, launcher with original artwork.
- Framework patch: widescreen HUD split for 16x16-tile layers plus a bottom-band API (`patches/snesrecomp-big-tile-hud-split.patch`).

Known gaps are listed in ROADMAP.md (only the first level was checked in depth).
