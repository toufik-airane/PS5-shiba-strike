#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Pack the transparent pixel art into the title. No decoder needed at runtime."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
IMAGES = ('pilot', 'expressions', 'crew', 'falcon', 'logo', 'sky')


def pack(out, name):
    with Image.open(ROOT / 'assets' / (name + '.png')) as src:
        image = src.convert('RGBA')
    indexed = image.convert('RGB').quantize(255, dither=Image.Dither.NONE)
    palette = indexed.getpalette()
    pixels = bytes(i + 1 if alpha else 0 for i, alpha in
                   zip(indexed.tobytes(), image.getchannel('A').tobytes()))
    out.write(f'static const Ink {name}_colors[] = {{0,\n')
    for i in range(0, len(palette), 3):
        out.write('0x%02x%02x%02x,' % tuple(palette[i:i+3]))
    out.write(f'\n}};\nstatic const uint8_t {name}_pixels[] = {{\n')
    for i in range(0, len(pixels), 48):
        out.write(','.join(map(str, pixels[i:i+48])) + ',\n')
    out.write(f'}};\nstatic const Print {name} = {{ {image.width}, {image.height}, '
              f'{name}_colors, {name}_pixels }};\n')


def main():
    target = ROOT / 'build' / 'artwork.h'
    target.parent.mkdir(exist_ok=True)
    temp = target.with_suffix('.tmp')
    with temp.open('w', encoding='ascii') as out:
        out.write('/* Pixel art packed by tools/pack_art.py. */\n')
        for name in IMAGES:
            pack(out, name)
    temp.replace(target)


if __name__ == '__main__':
    main()
