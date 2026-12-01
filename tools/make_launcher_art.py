#!/usr/bin/env python3
"""Launcher box art / icons, drawn as low-res pixel art and scaled up with nearest-neighbour so it
sits with the game's SNES look. Original artwork only: a night sky, a floating soul flame over a
planted sword and layered mountains. No game sprites, characters, logos or screenshots."""
import math, glob, random
from PIL import Image, ImageDraw, ImageFont
fp = glob.glob('recomp-ui/assets/common/fonts/GunmanPixel.ttf')[0]
OUT = (14, 10, 40)
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
SKY = [(10, 8, 44), (22, 20, 84), (38, 42, 128), (58, 80, 164), (96, 130, 196), (170, 190, 220)]

def put(px, W, H, x, y, c):
    if 0 <= x < W and 0 <= y < H: px[x, y] = c

def disc(cx, cy, r):
    return {(x, y) for x in range(int(cx - r - 1), int(cx + r + 2)) for y in range(int(cy - r - 1), int(cy + r + 2))
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r}

def shape(px, W, H, mask, colour_fn, outline=OUT):
    for (x, y) in mask: put(px, W, H, x, y, colour_fn(x, y))
    for (x, y) in mask:
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            if (x + dx, y + dy) not in mask: put(px, W, H, x, y, outline); break

def art(W, H, detail=True):
    im = Image.new("RGB", (W, H)); px = im.load()
    hor = int(H * .72)
    for y in range(H):
        for x in range(W):
            t = min(y / hor, 1.0) * (len(SKY) - 1); i = min(int(t), len(SKY) - 2); f = t - i
            px[x, y] = SKY[i + 1] if f * 16 > BAYER[y % 4][x % 4] else SKY[i]
    rnd = random.Random(7)
    if detail:
        for _ in range(W // 2):
            x, y = rnd.randrange(W), rnd.randrange(int(H * .5))
            put(px, W, H, x, y, (255, 255, 230) if rnd.random() < .5 else (170, 190, 255))
    # layered mountains
    def ridge(base, amp, ph, col, lite):
        def top(x): return base + amp * (math.sin(x / W * 5 + ph) * .6 + math.sin(x / W * 11 + ph * 2) * .4)
        m = {(x, y) for x in range(W) for y in range(int(top(x)), H)}
        shape(px, W, H, m, lambda x, y: lite if y < top(x) + 1.5 else col)
    ridge(H * .66, H * .05, 0.4, (30, 40, 96), (70, 90, 160))
    ridge(H * .76, H * .045, 2.1, (22, 30, 74), (52, 70, 130))
    ridge(H * .86, H * .03, 4.0, (14, 20, 52), (36, 52, 100))
    cx = W * .5
    # soul flame: teardrop with a bright core and a halo
    fy = H * .30; r = W * .17
    if detail:
        for k, col in ((2.6, (40, 60, 150)), (2.0, (60, 100, 190)), (1.5, (96, 150, 224))):
            for (x, y) in disc(cx, fy, r * k):
                if (x + y) % 2 == 0: put(px, W, H, x, y, col)
    flame = set()
    for y in range(int(fy - r * 2.1), int(fy + r + 1)):
        for x in range(int(cx - r - 1), int(cx + r + 2)):
            dy = y - fy
            w = r * math.sqrt(max(0, 1 - (dy / r) ** 2)) if dy >= 0 else r * max(0, 1 + dy / (r * 2.0)) ** 1.6
            if abs(x - cx) <= w: flame.add((x, y))
    shape(px, W, H, flame, lambda x, y: (120, 220, 255) if abs(x - cx) < r * .45 and y > fy - r * .6 else (60, 160, 240))
    shape(px, W, H, disc(cx, fy + r * .25, r * .4), lambda x, y: (235, 252, 255), outline=(235, 252, 255))
    # planted sword (generic cross-hilt blade), point down into the front ridge
    by = int(H * .93); top = int(H * .5)
    blade = {(x, y) for y in range(top + 6, by) for x in range(int(cx - 2), int(cx + 3))
             if abs(x - cx + .5) <= 2.4 * (1 - (y - top - 6) / max(1, (by - top)) * .7)}
    shape(px, W, H, blade, lambda x, y: (232, 240, 255) if x < cx else (150, 176, 224))
    guard = {(x, y) for x in range(int(cx - W * .13), int(cx + W * .13) + 1) for y in range(top + 2, top + 6)}
    shape(px, W, H, guard, lambda x, y: (255, 204, 80) if y < top + 4 else (214, 150, 40))
    grip = {(x, y) for x in range(int(cx - 1), int(cx + 2)) for y in range(top - 4, top + 2)}
    shape(px, W, H, grip, lambda x, y: (150, 70, 60))
    shape(px, W, H, disc(cx, top - 6, 2.2), lambda x, y: (255, 204, 80))
    return im

def up(im, k): return im.resize((im.width * k, im.height * k), Image.NEAREST)

box = up(art(90, 125), 3); d = ImageDraw.Draw(box)
f = ImageFont.truetype(fp, 40); f2 = ImageFont.truetype(fp, 18)
for t, y, ff, c in (("SOUL", 40, f, (255, 244, 210)), ("BLAZER", 80, f, (255, 244, 210))):
    d.text((137, y + 3), t, font=ff, fill=OUT, anchor="mm"); d.text((135, y), t, font=ff, fill=c, anchor="mm")
d.text((136, 353), "RECOMP", font=f2, fill=OUT, anchor="mm"); d.text((134, 351), "RECOMP", font=f2, fill=(255, 255, 255), anchor="mm")
box.save('launcher_assets/img/boxart.tga')
up(art(48, 48, detail=False), 2).save('launcher_assets/img/brand_game.tga')
ic = up(art(64, 64), 4); ic.save('launcher_assets/icon/soulblazer.png')
ic.save('launcher_assets/icon/soulblazer.ico', sizes=[(16, 16), (32, 32), (64, 64), (128, 128), (256, 256)])
