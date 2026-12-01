#!/usr/bin/env python3
"""Launcher box art / icons, drawn as low-res pixel art and scaled up with nearest-neighbour so it
sits with the game's SNES look. Original artwork only: seaside, scallop shell, flowers, hills.
No game sprites, characters, logos or screenshots."""
import math, glob
from PIL import Image, ImageDraw, ImageFont
fp = glob.glob('recomp-ui/assets/common/fonts/GunmanPixel.ttf')[0]
OUT = (38, 22, 70)
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
SKY = [(62, 96, 224), (88, 128, 236), (122, 160, 244), (170, 196, 248), (226, 226, 250), (255, 236, 196)]
SEA = [(40, 66, 170), (48, 82, 192), (60, 104, 214), (84, 132, 232)]

def put(px, W, H, x, y, c):
    if 0 <= x < W and 0 <= y < H: px[x, y] = c

def shape(px, W, H, mask, colour_fn):
    """Fill mask pixels via colour_fn(x,y) and outline its border."""
    for (x, y) in mask:
        put(px, W, H, x, y, colour_fn(x, y))
    for (x, y) in mask:
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if (nx, ny) not in mask and 0 <= nx < W and 0 <= ny < H: put(px, W, H, x, y, OUT); break

def disc(cx, cy, r):
    return {(x, y) for x in range(int(cx - r - 1), int(cx + r + 2)) for y in range(int(cy - r - 1), int(cy + r + 2)) if (x - cx) ** 2 + (y - cy) ** 2 <= r * r}

def art(W, H, sunpos, detail=True):
    im = Image.new("RGB", (W, H)); px = im.load()
    hor = int(H * .56)
    for y in range(H):
        for x in range(W):
            if y < hor:
                t = y / hor * (len(SKY) - 1); i = int(t); f = t - i
                c = SKY[min(i + 1, len(SKY) - 1)] if f * 16 > BAYER[y % 4][x % 4] else SKY[i]
            else:
                k = (y - hor) // max(2, (H - hor) // 8); c = SEA[min(len(SEA) - 1, k // 2)]
                if (y - hor) % 4 == 2 and (x + (y - hor) * 3) % 7 < 2: c = (190, 220, 255)
            px[x, y] = c
    # sun with glow
    sx, sy = sunpos; r = max(5, W // 8)
    shape(px, W, H, disc(sx, sy, r), lambda x, y: (255, 246, 160) if (x - sx) + (y - sy) < -r * .4 else (255, 214, 90))
    # clouds
    if detail:
        for cx, cy, s in ((W * .62, H * .13, 1.0), (W * .86, H * .3, .7), (W * .3, H * .36, .65)):
            m = disc(cx, cy, 4 * s) | disc(cx + 5 * s, cy + 1, 3.2 * s) | disc(cx - 5 * s, cy + 1.5, 2.8 * s) | disc(cx + 1 * s, cy - 2.5 * s, 3.4 * s)
            for (x, y) in m: put(px, W, H, x, y, (255, 255, 255) if y < cy + 1 else (214, 226, 252))
    # far island
    ix, iy, ir = W * .76, hor + 1, W * .2
    m = {(x, y) for (x, y) in disc(ix, iy + ir * .5, ir) if y <= iy + 1}
    shape(px, W, H, m, lambda x, y: (96, 178, 120) if y < iy - ir * .2 else (60, 140, 100))
    # hills
    def ground(base, amp, phase, dark, mid, lite):
        def top(x): return base + amp * math.sin(x / W * 2 * math.pi + phase)
        m = {(x, y) for x in range(W) for y in range(int(top(x)), H)}
        shape(px, W, H, m, lambda x, y: lite if y < top(x) + 2 else (mid if y < top(x) + H * .07 else dark))
    ground(H * .83, H * .035, 0.6, (34, 140, 62), (50, 176, 70), (150, 240, 96))
    # scallop shell
    R = int(W * .36); cx = int(W * .5); by = int(H * .86)
    fan = {(x, y) for x in range(cx - R, cx + R + 1) for y in range(by - int(R * 1.3), by + 1)
           if (x - cx) ** 2 + ((y - by) * .8) ** 2 <= R * R and y < by}
    def shade(x, y):
        a = math.atan2(by - y, x - cx); rib = int((a / math.pi) * 9)
        d = math.hypot(x - cx, y - by) / R
        base = [(255, 168, 70), (246, 128, 56)][rib % 2]
        if d > .86: base = (255, 204, 120) if rib % 2 == 0 else (255, 178, 90)
        if d < .22: base = (214, 90, 50)
        if (x - cx) + (by - y) < -R * .55: base = tuple(int(c * .82) for c in base)
        return base
    shape(px, W, H, fan, shade)
    hinge = {(x, y) for x in range(cx - R // 4, cx + R // 4 + 1) for y in range(by - 1, by + max(3, R // 4))}
    shape(px, W, H, hinge, lambda x, y: (226, 98, 58))
    for k in range(3): put(px, W, H, cx - R // 2 + k, by - int(R * .62) - k, (255, 240, 200))
    # flowers
    def flower(fx, fy, r, col):
        m = set()
        for k in range(4):
            a = k * math.pi / 2 + .5
            m |= disc(fx + math.cos(a) * r, fy + math.sin(a) * r, r * .72)
        shape(px, W, H, m, lambda x, y: col)
        shape(px, W, H, disc(fx, fy, r * .45), lambda x, y: (255, 226, 70))
    if detail:
        flower(W * .13, H * .78, W * .08, (255, 96, 128))
        flower(W * .88, H * .74, W * .07, (110, 190, 255))
        for gx, gy in ((.1, .62), (.9, .5), (.5, .3)):
            shape(px, W, H, disc(W * gx, H * gy, W * .035), lambda x, y: (255, 206, 60) if x < W * gx else (230, 150, 30))
    return im

def up(im, k): return im.resize((im.width * k, im.height * k), Image.NEAREST)

box = up(art(90, 125, (20, 34)), 3); d = ImageDraw.Draw(box)
f = ImageFont.truetype(fp, 44); f2 = ImageFont.truetype(fp, 18)
d.text((137, 56), "SOULBLAZER", font=f, fill=OUT, anchor="mm"); d.text((135, 52), "SOULBLAZER", font=f, fill=(255, 244, 210), anchor="mm")
d.text((136, 351), "RECOMP", font=f2, fill=OUT, anchor="mm"); d.text((134, 349), "RECOMP", font=f2, fill=(255, 255, 255), anchor="mm")
box.save('launcher_assets/img/boxart.tga')
up(art(48, 48, (10, 11), detail=False), 2).save('launcher_assets/img/brand_game.tga')
ic = up(art(64, 64, (13, 14)), 4); ic.save('launcher_assets/icon/soulblazer.png')
ic.save('launcher_assets/icon/soulblazer.ico', sizes=[(16, 16), (32, 32), (64, 64), (128, 128), (256, 256)])
