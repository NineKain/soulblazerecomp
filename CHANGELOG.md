# Changelog

## 1.1.5
- Fixed: the 1.1.4 package was missing the self-healing margin. I deleted the call to it while cleaning up debug code, so 1.1.4 behaved like 1.1.3 without the refill hook. 1.1.5 restores it. Rechecked by walking up, right, down and left from your pier save (a stale strip of a different screen at the left edge is gone) and your bridge save.

## 1.1.4
- Fixed: progressive widescreen corruption while walking (wooden bridge, "gets worse and worse"), stale rows after vertical scrolling, and half-old screens on map entry. Replaced the 1.1.2/1.1.3 refill with a self-healing margin: every frame the visible window is compared with the tiles the game's own map data and block table say should be there, and any stale tile is rewritten. It only touches a layer whose normal 256 px window already matches its map data, so the translucent mist layer is left alone. Checked by walking all directions on your bridge, mine, waterfall and pier saves.
- Fixed: reverting to 4:3 at the right end of wide maps (the game's 10-bit scroll register wraps there).
- Removed: the 1.1.2/1.1.3 refill hook, which could stall the game after loading a state (and with it the music). Music after loading a state restarts correctly with MSU-1 here (verified by status), but I could not listen to audio, so tell me if it still stops.

## 1.1.3
- Fixed: a freshly entered map could still show half the screen from the previous map (your "Mine, West Passage" save). The margin refill now also runs when the map size changes and once more about a third of a second after a map or view change, because the game moves the camera after placing the hero. Your save loads clean and walking around it stays clean; a live map entry still could not be triggered here.

## 1.1.2
- Fixed: stale blocks of tiles in the widescreen margins (a chopped-off waterfall, pieces of another screen) after a screen transition, a map entry or loading a state. When the camera jumps, a scrolling view starts, or a state is loaded, the game's own map fill now runs once so the margins hold the right tiles. Checked on the three saves that showed it (waterfall, bridge/pier, and the transition ones); the live map-entry transition itself still could not be triggered here.
- Known: the translucent mist layer repeats every 512 px, so its cloud shapes can show a seam in very wide views. This is how the original layer is built, not a loading error.

## 1.1.1
- Fixed: loading a savestate left the previous MSU-1 track playing. The track for the restored song is now started (or the SPC music used if that track is missing).

## 1.1.0
- New: MSU-1 music. Drop the Soul Blazer MSU-1 pack (`sb_msu1-<N>.pcm` files) next to the game (or the ROM, or in an `msu1/` folder beside either) and the recomp streams them instead of the SPC music. No pack, no change: the original music plays, and any single missing track falls back to the SPC song.
- The track logic is a native port of the song-id mapping, fades, boss and pause handling from Conn's Soul Blazer MSU-1 patch (the patch ROM itself is not needed; use the plain relocalization ROM). Pack authors: see the zeldix.net thread for the pack.
- Verified: all hook sites fire, track ids (210, 177, 232 ...) are selected and loaded, and missing tracks fall back. NOT verified by ear (the test rig has no audio output): that the SPC music is fully silenced under a PCM track and that fades sound right.

## 1.0.2
- Fixed: the pause/area-name banner ("Mine, West Passage") showed scrambled glyphs because it straddled the boundary between the HUD zone and the centred text zone. The two zones now meet below it.
- Fixed: the ENEMY health bar sat in the middle of the screen instead of under the PLAYER bar. It is now pinned to the left corner with the rest of the HUD.

## 1.0.1
- Fixed: the hero walking by itself with a slightly off-centre analog stick. The default stick deadzone was 10%; it is now 25%, and an existing config.ini still holding the old 10% default is moved to the new one automatically.
- New: STICK DEADZONE (5-60%) in Settings > Controls.

## 1.0.0
First stable release. No code changes since 0.2.5; documentation brought up to date and the known-untested areas stated plainly in the README.

## 0.2.5
- Widescreen hardening: the tile-ring loader margins no longer depend on the previous frame being a scrolling map, so the first frame of a map entered from a room, menu or load should not show a stale strip on the right. Not verified on a real map transition (no save available); regression-checked in the grass and swamp saves.

## 0.2.4
- Settings menu: new "A=OK  B=CANCEL" ON/OFF row for the A/B swap (menus and dialogue only; sword stays on B).
- Widescreen re-checked in the swamp save: walking in all four directions, enemies and bridges in the margins, no stale columns, hero centred mid-map and drifting only at real map edges.

## 0.2.3
- Controls: in menus and while a text box is open, A now confirms/interacts and B cancels (the game has them the other way round). In free play nothing changes: B stays the sword. Turn it off with `swapab=0` in `sb_menu.ini` (no menu row yet).
- Fixed: the INSTANT text speed was not loaded from `sb_menu.ini` (it fell back to FASTEST). Instant now really fast-forwards while text types (a small TURBO tag shows meanwhile).

## 0.2.2
- Dialogue boxes and other text in the lower screen now stay centred in the widescreen frame, including at map edges (new renderer option PpuSetWidescreenCenterBand for the BG3 text layer).

## 0.2.1
- Fixed: maps whose terrain scrolls on the other background layer (e.g. the swamp/island areas) snapped back to 4:3.
- Fixed: stale/garbled strip on the right side in widescreen. The tile ring loader now loads the margin columns ahead of the camera, and the map-load fill starts at the left margin.
- Text speed: added INSTANT (fast-forwards while dialogue types, then returns to normal speed).
- INSTANT verified on a real NPC dialogue (a full line prints in about a second). Dialogue boxes sit in the 4:3 area, so at map edges they are not screen-centred (known gap).

## 0.2.0
- Widescreen in scrolling maps (extra terrain from the tile ring, actors drawn in the margins, HUD pinned to the corners, hero centred). Menus and fixed rooms stay 4:3, black bars.
- Text speed option (normal / fast / fastest) in the settings menu.
- Known gaps: dialogue boxes offset at map edges, bosses/transitions untested.

## 0.1.0 (2026-12-01)

First pre-release. Native Windows/Linux port of Soul Blazer Relocalization v1.1 (SNES, USA) built on snesrecomp: 60 fps, save states, rewind, gamepad, CRT filter, settings menu and launcher. The picture is the original 4:3, centred with black bars (no widescreen yet). Original launcher art.
