# Roadmap

## 0.1.0: pre-release

Native port with 4:3 picture, centred, black bars. No widescreen yet.

## Next: widescreen

Findings so far (Relocalization v1.1 ROM):

- Mode 1, BG1/BG2/BG3 + sprites. BG scroll is written once per frame from WRAM
  shadows (BG1 X/Y at $033A/$033C, BG2 at $033E/$0340, BG3 at $0386/$0388),
  so there are no mid-frame scroll splits to handle.
- The camera follows the player ($0374/$0376) and is clamped to the map:
  X in [0, $0342-256], Y in [0, $0344-$03CA]. $0342/$0344 are the map width and
  height in pixels, so the room bounds for margins are known.
- Fixed single-screen rooms (e.g. the first lair) have width 256, so they must
  stay 4:3 with black bars.
- The BG tilemap is a streamed ring buffer (columns written from a WRAM map by
  the loader at 02:8163 / 02:832f). Columns beyond the 256 px view are not
  loaded, so margins need either shifting the loader's lead or a map provider.

Not done: margin rendering, sprite culling, HUD placement, pause/menu/dialogue
handling, and verification in any scrolling area. Needs a save state in a
scrolling area to test properly.

## Verification gaps

- Windows build never run on real hardware.
- No level played through; no boss fought.
- CRT filter only checked on a software renderer.
