"""Render recorded C++ positions with a fixed palette and three ticks of history."""
import random
import sys
from itertools import groupby
from PIL import Image, ImageDraw

colors = """
070e1b 0c1728 112137 162c42 223e56 385871 59738a 91afbc
1a4755 238187 42dbbf abffe1
4c3344 a95352 ff9364 ffe0a0
302c57 664e96 bda1ff f2deff
""".split()
palette = bytes.fromhex(''.join(colors)).ljust(768, b'\0')


def read(file):
    return list(map(int, next(file).split()))


with open(sys.argv[1]) as stream:
    width, height, count, half = read(stream)
    walls = []
    for line in stream:
        if line.strip() == 'frames':
            break
        x, *mask = map(int, line.split())
        walls.append((x, mask))
    frames = [[read(stream) for _ in range(count)] for _ in range(width)]

rng = random.Random(741)
W, H = width * 2, height * 2
base = Image.new('P', (W, H + 24), 1)
base.putpalette(palette)
draw = ImageDraw.Draw(base)
box = draw.rectangle
for x in range(0, W, 16):
    for y in range(12, H + 12, 16):
        box((x, y, x + 14, y + 14), rng.choice([1, 1, 2]))
        draw.point((x, y), 4)
        if rng.random() < .12:
            for i in range(3):
                draw.line((x+5+i, y+6+i, x+5+i, y+10-i), 4)
for y in (0, H + 12):
    box((0, y, W, y+11), 0)
    for x in range(0, W, 16):
        box((x, y+2, x+14, y+9), 3)
        box((x+1, y+2, x+13, y+2), 5)
        box((x+3, y+5, x+10, y+6), 9 if x % 64 == 0 else 1)

for x, mask in walls:
    l, r = 2*(x-half), 2*(x+half)+1
    y = 12
    for solid, group in groupby(mask):
        end = y + 2 * len(list(group))
        if solid:
            box((l-2, y, r+3, end-1), 0)
            box((l, y, r, end-2), 4)
            box((l, y, l+1, end-2), 6)
            box((r-2, y, r, end-2), 3)
            for j in range(y+7, end-7, 9):
                box((l+3, j, r-4, j+5), 2)
                box((l+4, j+1, r-5, j+3), 3)
                draw.point((l+4, j+1), 7)
            for j in (y, end-5):
                box((l-2, j, r+2, j+4), 5)
                box((l-1, j+1, r+1, j+3), 12)
                box((l+1, j+1, r-1, j+2), 14)
                box((l+3, j+1, r-3, j+1), 15)
        y = end


def render(tick):
    image = base.copy()
    pen = ImageDraw.Draw(image)
    for age in (3, 2, 1, 0):
        for x, y, kind in frames[(tick-age) % width]:
            ink = (8 if kind < 3 else 12 if kind == 3 else 16) + 3 - age
            x, y = 2*x, 2*y+12
            pen.rectangle((x, y, x+1, y+1), ink)
            if age == 0:
                pen.point((x, y+1), ink-1)
    return image.resize((2*W, 2*(H+24)), Image.Resampling.NEAREST)


render(0).save(sys.argv[2], save_all=True,
               append_images=(render(t) for t in range(2, width, 2)),
               duration=50, loop=0, optimize=False)
