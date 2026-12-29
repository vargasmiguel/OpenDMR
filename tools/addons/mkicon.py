#!/usr/bin/env python3
"""An add-on's icon (addon_icon, addons/sdk/addon_api.h) from a picture, as a C file for its folder:

  python tools/addons/mkicon.py icon.png addons/<id>/icon.c

Best 40 x 40 pixels, or larger and square. Only one colour is kept, which the menu chooses: what is opaque is the icon, or,
in a picture without transparency, what is white on black. Needs Pillow.
"""
import argparse
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'image'))
import mkicons  # noqa: E402


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('picture')
    ap.add_argument('out')
    a = ap.parse_args()
    image = Image.open(a.picture).convert('RGBA')
    alpha = image.getchannel('A')
    level = image.convert('L') if alpha.getextrema() == (255, 255) else alpha
    mkicons.write_addon_icon(a.out, level.resize((mkicons.SIZE, mkicons.SIZE), Image.LANCZOS), '')


if __name__ == '__main__':
    main()
