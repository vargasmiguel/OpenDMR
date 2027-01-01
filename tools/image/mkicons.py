#!/usr/bin/env python3
"""Draws the large icons of the icon menus (our own drawings, no icon font) into src/graphics/icons_large.c, and those of
our add-ons (docs/addons.md) into src/modules/icons/ and addons/<id>/icon.c.

    py tools/image/mkicons.py [--png FILE]      FILE: all of them in a row, to look at

40 x 40 px, 4 bit coverage, two pixels a byte (framebuffer.h fb_draw_levels()). A new icon: a function here, its name in
src/graphics/icons_large.h in the same order; an add-on's: a function and its line in ADDON_ICONS.
"""
import argparse
import math
import os

from PIL import Image, ImageDraw

SIZE = 40
K = 8  # drawn this much larger, then scaled down
STROKE = 2.6
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
OUT = os.path.join(ROOT, 'src', 'graphics', 'icons_large.c')


class Pen:
    """Shapes in icon pixels, in white on black"""

    def __init__(self):
        self.image = Image.new('L', (SIZE * K, SIZE * K), 0)
        self.d = ImageDraw.Draw(self.image)

    @staticmethod
    def at(points):
        return [v * K for v in points]

    def line(self, *points, width=STROKE):
        self.d.line(self.at(points), fill=255, width=int(width * K), joint='curve')

    def box(self, x0, y0, x1, y1, r=3):
        self.d.rounded_rectangle(self.at((x0, y0, x1, y1)), r * K, outline=255, width=int(STROKE * K))

    def bar(self, x0, y0, x1, y1):
        self.d.rounded_rectangle(self.at((x0, y0, x1, y1)), K, fill=255)

    def ring(self, x, y, r, width=STROKE):
        self.d.ellipse(self.at((x - r, y - r, x + r, y + r)), outline=255, width=int(width * K))

    def disc(self, x, y, r):
        self.d.ellipse(self.at((x - r, y - r, x + r, y + r)), fill=255)

    def arc(self, x, y, r, start, end):
        self.d.arc(self.at((x - r, y - r, x + r, y + r)), start, end, fill=255, width=int(STROKE * K))

    def shape(self, *points):
        self.d.polygon(self.at(points), fill=255)


def zone(p):
    p.line(5, 32, 5, 9, 15, 9, 19, 14, 35, 14, 35, 32, 5, 32, 5, 30)


def contacts(p):
    p.ring(15, 14, 6)
    p.d.chord(p.at((4, 23, 26, 45)), 180, 360, outline=255, width=int(STROKE * K))
    p.arc(26, 14, 6, 270, 90)
    p.line(30, 24, 34, 28, 35, 33)


def last_heard(p):
    p.ring(20, 20, 15)
    p.line(20, 11, 20, 20, 27, 24)


def messages(p):
    p.box(4, 9, 36, 31)
    p.line(5, 11, 20, 22, 35, 11)


def aprs(p):
    p.ring(20, 15, 11)
    p.line(10.5, 19, 20, 36, 29.5, 19)
    p.disc(20, 15, 3.5)


def fm_radio(p):
    p.box(4, 14, 36, 33)
    p.line(9, 13, 29, 5)
    p.ring(26, 23.5, 5)
    p.line(9, 20, 16, 20)
    p.line(9, 26, 16, 26)


def tools(p):
    p.box(5, 14, 35, 33)
    p.line(14, 14, 14, 8, 26, 8, 26, 14)
    p.line(5, 22, 35, 22)
    p.shape(17, 19, 23, 19, 23, 26, 17, 26)


def options(p):
    for i in range(8):
        a = i * math.pi / 4
        p.line(20 + 10 * math.cos(a), 20 + 10 * math.sin(a), 20 + 16 * math.cos(a), 20 + 16 * math.sin(a), width=5)
    p.ring(20, 20, 11.5, width=4)


def about(p):
    p.ring(20, 20, 15)
    p.disc(20, 12.5, 2)
    p.line(20, 18, 20, 28.5, width=3.4)


def rssi(p):
    for i, height in enumerate((8, 14, 20, 27)):
        p.bar(6 + i * 7.6, 33 - height, 11 + i * 7.6, 33)


def freq_detect(p):
    p.ring(17, 17, 11.5)
    p.line(25.5, 25.5, 35, 35, width=4)
    p.line(10, 17, 13, 17, 15, 12, 18.5, 22, 20.5, 17, 24, 17, width=2)


def lockouts(p):
    p.ring(20, 20, 15)
    p.line(9.5, 9.5, 30.5, 30.5)


def gps(p):
    p.ring(20, 20, 10)
    p.disc(20, 20, 3)
    for ends in ((20, 4, 20, 10), (20, 30, 20, 36), (4, 20, 10, 20), (30, 20, 36, 20)):
        p.line(*ends)


def spectrum(p):
    p.line(4, 18, 9, 18, 12, 14, 15, 18, 18, 18, 21, 4, 24, 18, 28, 18, 30, 11, 32, 18, 36, 18, width=2.2)
    p.bar(4, 22, 36, 24)
    for y, spans in ((27, ((6, 11), (19, 24), (29, 33))), (31, ((10, 13), (19, 24))), (35, ((6, 9), (19, 24), (29, 33)))):
        for x0, x1 in spans:
            p.bar(x0, y, x1, y + 2)


def satellite(p):
    p.box(15, 13, 25, 27, 2)
    for x in (3, 27):
        p.box(x, 15, x + 10, 25, 0)
        p.line(x + 5, 15, x + 5, 25, width=1.6)
    p.image = p.image.rotate(40, center=(20 * K, 20 * K), resample=Image.BICUBIC)


def sstv(p):
    p.box(4, 7, 36, 33)
    p.disc(13, 15, 3)
    p.line(6, 30, 15, 21, 21, 27, 27, 18, 35, 28)


def acars(p):
    p.shape(20, 3, 22.5, 8, 22.5, 16, 37, 24, 37, 27.5, 22.5, 23.5, 22.5, 31, 27, 34, 27, 36.5, 20, 35, 13, 36.5, 13, 34,
            17.5, 31, 17.5, 23.5, 3, 27.5, 3, 24, 17.5, 16, 17.5, 8)


def tetra(p):
    p.arc(20, 11, 7, -50, 50)
    p.arc(20, 11, 13, -50, 50)
    p.arc(20, 11, 7, 130, 230)
    p.arc(20, 11, 13, 130, 230)
    p.disc(20, 11, 3)
    p.line(20, 12, 11, 36)
    p.line(20, 12, 29, 36)
    p.line(14.5, 27, 25.5, 27)


def aprsqr(p):
    for x, y in ((5, 5), (23, 5), (5, 23)):
        p.box(x, y, x + 12, y + 12, 1.5)
        p.bar(x + 4, y + 4, x + 8, y + 8)
    for x, y in ((23, 23), (31, 23), (27, 27), (23, 31), (31, 31)):
        p.d.rectangle(p.at((x, y, x + 4, y + 4)), fill=255)


def freqcopy(p):
    p.line(12, 9, 12, 5, 35, 5, 35, 27, 31, 27)
    p.box(4, 12, 28, 36)
    p.line(8, 24, 11, 24, 13.5, 18, 18.5, 30, 21, 24, 24, 24, width=2.2)


def hotspot(p):
    p.box(5, 23, 35, 35)
    p.disc(12, 29, 2)
    p.line(19, 29, 29, 29, width=2.2)
    p.disc(20, 17.5, 2.4)
    p.arc(20, 19, 8, 215, 325)
    p.arc(20, 19, 14, 215, 325)


def blocks(p, *cells):
    for x, y in cells:
        p.box(5 + 10 * x, 5 + 10 * y, 14.4 + 10 * x, 14.4 + 10 * y, 2)


def tetris(p):
    blocks(p, (1, 0), (0, 1), (1, 1), (2, 1))
    for x in range(3):
        p.bar(5 + 10 * x, 27, 14.4 + 10 * x, 35)


def snake(p):
    p.line(6, 33, 28, 33, 28, 22, 10, 22, 10, 10, 24, 10, width=5)
    for x, y in ((6, 33), (24, 10)):
        p.disc(x, y, 2.5 if x == 6 else 4.5)
    p.d.ellipse(p.at((24, 7.6, 26, 9.6)), fill=0)
    p.disc(34, 10, 2.4)


def pacman(p):
    p.d.pieslice(p.at((4, 6, 32, 34)), 35, 325, fill=255)
    p.d.ellipse(p.at((18, 10, 21.6, 13.6)), fill=0)
    p.disc(28, 20, 2.2)
    p.disc(35.5, 20, 2.2)


def addons(p):
    for x, y in ((5, 5), (5, 22), (22, 22)):
        p.box(x, y, x + 13, y + 13, 3)
    p.line(28.5, 5.5, 28.5, 17.5)
    p.line(22.5, 11.5, 34.5, 11.5)


def general(p):
    for y, knob in ((10, 26), (20, 13), (30, 22)):
        p.line(5, y, 35, y)
        p.disc(knob, y, 4.5)


def radio(p):
    p.line(20, 16, 20, 36)
    p.disc(20, 13, 3.5)
    for r in (9, 15):
        p.arc(20, 13, r, 135, 225)
        p.arc(20, 13, r, -45, 45)


def display(p):
    p.box(4, 7, 36, 28)
    p.line(20, 28, 20, 34)
    p.line(12, 34, 28, 34)


def sound(p):
    p.shape(4, 15, 11, 15, 20, 7, 20, 33, 11, 25, 4, 25)
    p.arc(20, 20, 7.5, -50, 50)
    p.arc(20, 20, 14, -50, 50)


def keys(p):
    for x in (10, 20, 30):
        for y in (7, 15.7, 24.3, 33):
            p.bar(x - 3, y - 2.6, x + 3, y + 2.6)


def language(p):
    p.ring(20, 20, 15)
    p.d.ellipse(p.at((13, 5, 27, 35)), outline=255, width=int(2.2 * K))
    p.line(5, 20, 35, 20, width=2.2)


def calibration(p):
    p.arc(20, 24, 16, 180, 360)
    p.line(4, 24, 4, 29, 36, 29, 36, 24)
    p.line(20, 24, 28, 14)
    p.disc(20, 24, 3)


def freq_cal(p):
    p.line(3, 20, 7, 11, 11, 11, 17, 29, 21, 29, 27, 11, 31, 11, 37, 24)
    p.line(20, 3, 20, 8)
    p.line(20, 33, 20, 38)


def contact(p):
    p.ring(20, 13, 7.5)
    p.d.chord(p.at((6, 24, 34, 48)), 180, 360, outline=255, width=int(STROKE * K))


def contact_add(p):
    p.ring(15, 13, 7)
    p.d.chord(p.at((2, 24, 28, 48)), 180, 360, outline=255, width=int(STROKE * K))
    p.line(32, 13, 32, 25)
    p.line(26, 19, 38, 19)


def tray(p):
    p.line(5, 22, 5, 34, 35, 34, 35, 22)
    p.line(5, 25, 13, 25, 15, 29, 25, 29, 27, 25, 35, 25)


def inbox(p):
    tray(p)
    p.line(20, 5, 20, 20)
    p.line(14, 15, 20, 21, 26, 15)


def outbox(p):
    tray(p)
    p.line(20, 7, 20, 22)
    p.line(14, 12, 20, 6, 26, 12)


def write(p):
    p.line(7, 33, 9, 25, 27, 7, 33, 13, 15, 31, 7, 33, 9, 25)
    p.line(23, 11, 29, 17)
    p.line(21, 34, 34, 34)


def presets(p):
    p.box(4, 6, 36, 28)
    p.shape(10, 27, 10, 36, 19, 27)
    p.line(11, 14, 29, 14, width=2.2)
    p.line(11, 20, 23, 20, width=2.2)


def beacon(p):
    p.shape(4, 18, 36, 5, 24, 36, 18, 23)
    p.d.line(p.at((18, 23, 28, 13)), fill=0, width=int(2 * K))


def handset(p):
    p.box(11, 11, 29, 37)
    p.line(15, 11, 15, 3)
    p.box(15.5, 15.5, 24.5, 22.5, 1)
    p.line(16, 28, 24, 28, width=2)
    p.line(16, 32, 24, 32, width=2)


def chip(p):
    p.box(10, 10, 30, 30)
    p.bar(16, 16, 24, 24)
    for at in (15, 20, 25):
        p.line(at, 4, at, 10, width=2)
        p.line(at, 30, at, 36, width=2)
        p.line(4, at, 10, at, width=2)
        p.line(30, at, 36, at, width=2)


ICONS = (zone, contacts, last_heard, messages, aprs, fm_radio, tools, options, about, rssi, freq_detect, lockouts, gps,
         addons, general, radio, display, sound, keys, language, calibration, freq_cal, contact,
         contact_add, inbox, outbox, write, presets, beacon, handset, chip)


# The add-ons' own, in their .mod files: where each goes
ADDON_ICONS = {
    'src/modules/icons/satellites.c': satellite,
    'src/modules/icons/sstv.c': sstv,
    'src/modules/icons/acars.c': acars,
    'src/modules/icons/tetra.c': tetra,
    'src/modules/icons/aprsqr.c': aprsqr,
    'src/modules/icons/hotspot.c': hotspot,
    'src/modules/icons/freqcopy.c': freqcopy,
    'src/modules/icons/spectrum.c': spectrum,
    'addons/tetris/icon.c': tetris,
    'addons/snake/icon.c': snake,
    'addons/pacman/icon.c': pacman,
}


def drawn(icon):
    pen = Pen()
    icon(pen)
    return pen.image.resize((SIZE, SIZE), Image.LANCZOS)


def rows(image, indent):
    """The image as the lines of a C initializer: 4 bit levels, two pixels a byte"""
    levels = [(v * 15 + 127) // 255 for v in image.tobytes()]
    data = [(levels[i] << 4) | levels[i + 1] for i in range(0, len(levels), 2)]
    return ''.join(indent + ' '.join('0x%02X,' % b for b in data[i:i + 20]) + '\n' for i in range(0, len(data), 20))


def write_addon_icon(path, image, licence):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(licence + '// The add-on\'s icon (addon_api.h), generated: do not edit\n\n#include "addon_api.h"\n\n'
                'const uint8_t addon_icon[ADDON_ICON_BYTES] = {\n' + rows(image, '    ') + '};\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--png')
    args = ap.parse_args()
    with open(OUT, encoding='utf-8') as f:  # its licence and head stay
        head = f.read().split('// Generated', 1)[0]
    out = [head + '// Generated by tools/image/mkicons.py: do not edit\n\n#include "icons_large.h"\n#include "hw.h"\n\n'
           'const uint8_t icons_large[ICONS_LARGE_COUNT][ICONS_LARGE_BYTES] FLASH_CONST = {\n']
    images = [drawn(icon) for icon in ICONS]
    for icon, image in zip(ICONS, images):
        out.append('    [ICONS_LARGE_%s] = {\n' % icon.__name__.upper())
        out.append(rows(image, '        '))
        out.append('    },\n')
    out.append('};\n')
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write(''.join(out))
    for path, icon in ADDON_ICONS.items():
        path = os.path.join(ROOT, path)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        images.append(drawn(icon))
        write_addon_icon(path, images[-1], head)
    if args.png:
        sheet = Image.new('L', (SIZE * len(images), SIZE))
        for i, image in enumerate(images):
            sheet.paste(image, (i * SIZE, 0))
        sheet.save(args.png)


if __name__ == '__main__':
    main()
