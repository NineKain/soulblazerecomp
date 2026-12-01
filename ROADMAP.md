# Roadmap

## 0.1.0: released

## Next

- Arena margins show only an extended floor and sky; decorations on the ring's far side (spikes, flowers) can appear in the margins.
- BG2 backdrop is mirrored; levels where it scrolls could use the real extended content instead.
- Widescreen pause screen, title cards and map.

## Verification gaps

- Run the Windows build on real hardware (it was cross-compiled and never run).
- Each level was checked at its start (and several while walking) via a debug level-select; none was played through to the end. Screen shake, end-of-level and boss transitions are unverified.
- Right/left level ends were only checked by playing; no exhaustive pass.
- Pause and the level title card use the plain centred 4:3 picture (no widescreen).
- Audio during transitions, 16:9 vs 21:9 on real displays.

## Ideas

- Widescreen pause screen and map.
- Auto-resume, screenshot hotkey.
- Per-level widescreen checks and fixes.
