#!/usr/bin/env python3
"""Makes an add-on's .mod file (addons/sdk/addon_api.h addon_header_t) from its linked ELF and flat binary; run by
addons/Makefile:

  python tools/addons/mkaddon.py tetris.elf tetris.bin tetris.mod --id tetris --target 1 --name Tetris --version 1.0
"""
import argparse
import os
import re
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
MAGIC = b'HAMADD01'
HEADER_SIZE = 128
HEADER = '<8s4H5I12s24s12s2I32x'  # then the CRC-32 of these 124 bytes
FLAG_NATIVE = 1  # it goes with one build of the firmware


def api_version():
    """(ADDON_API_MAJOR, ADDON_API_MINOR) of the SDK here"""
    text = open(os.path.join(HERE, '..', '..', 'addons', 'sdk', 'addon_api.h'), encoding='utf-8').read()
    return tuple(int(re.search(r'#define ADDON_API_%s (\d+)' % part, text).group(1)) for part in ('MAJOR', 'MINOR'))


def elf_symbols(data):
    """name -> value of an ELF32 little endian file"""
    if data[:6] != b'\x7fELF\x01\x01':
        raise ValueError('not a 32-bit little endian ELF file')
    offset, = struct.unpack_from('<I', data, 0x20)
    size, count = struct.unpack_from('<HH', data, 0x2E)
    sections = [struct.unpack_from('<10I', data, offset + (i * size)) for i in range(count)]
    symbols = {}
    for s in sections:
        if s[1] != 2:  # SHT_SYMTAB
            continue
        strings = sections[s[6]][4]
        for at in range(s[4], s[4] + s[5], 16):
            name, value = struct.unpack_from('<II', data, at)
            start = strings + name
            symbols[data[start:data.index(b'\0', start)].decode('ascii')] = value
    return symbols


def firmware_build(data):
    """The number of a build, from its firmware data (src/services/fwdata.c)"""
    if data[:8] != b'ODMRDAT1':
        raise ValueError('not the firmware data')
    return struct.unpack_from('<I', data, 8)[0]


def field(what, text, size):
    data = text.encode('utf-8')
    if not data or len(data) >= size:
        raise ValueError('%s "%s": 1 to %d bytes' % (what, text, size - 1))
    return data


def build(image, load, memory_end, entry, target, ident, name, version, api, firmware=None, icon=0):
    if not re.fullmatch(r'[a-z0-9-]+', ident):
        raise ValueError('id "%s": a-z, 0-9 and - only' % ident)
    header = struct.pack(HEADER, MAGIC, target, api[0], api[1], 0 if firmware is None else FLAG_NATIVE, load,
                         len(image), memory_end - load, entry,
                         zlib.crc32(image), field('id', ident, 12), field('name', name, 24),
                         field('version', version, 12), firmware or 0, icon)
    return header + struct.pack('<I', zlib.crc32(header)) + image


def parse(data):
    """The header's fields of a whole .mod file (or of its first bytes: image False); ValueError: not one"""
    if len(data) < HEADER_SIZE or data[:8] != MAGIC:
        raise ValueError('not an add-on (.mod) file')
    if zlib.crc32(data[:HEADER_SIZE - 4]) != struct.unpack_from('<I', data, HEADER_SIZE - 4)[0]:
        raise ValueError('its header is damaged')
    f = struct.unpack_from(HEADER, data)

    def string(b):
        return b.split(b'\0', 1)[0].decode('utf-8', 'replace')
    return {'target': f[1], 'api': (f[2], f[3]), 'load': f[5], 'image_size': f[6], 'memory_size': f[7],
            'entry': f[8], 'crc': f[9], 'id': string(f[10]), 'name': string(f[11]), 'version': string(f[12]),
            'native': bool(f[4] & FLAG_NATIVE), 'firmware_build': f[13], 'icon': f[14], 'length': HEADER_SIZE + f[6]}


def check(data):
    """parse() of a file with its image checked too"""
    info = parse(data)
    if len(data) != info['length'] or zlib.crc32(data[HEADER_SIZE:]) != info['crc']:
        raise ValueError('it is damaged or cut short')
    return info


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('elf')
    p.add_argument('bin')
    p.add_argument('mod')
    p.add_argument('--id', required=True)
    p.add_argument('--target', type=int, required=True)
    p.add_argument('--name', required=True)
    p.add_argument('--version', required=True)
    p.add_argument('--firmware', help='a native one: the opendmr_data.bin of the build it was linked with')
    a = p.parse_args()
    try:
        symbols = elf_symbols(open(a.elf, 'rb').read())
        image = open(a.bin, 'rb').read()
        load = symbols['__image_start']
        if len(image) != symbols['__image_end'] - load:
            raise ValueError('%s has %d bytes, the image %d: a section addon.ld does not place'
                             % (a.bin, len(image), symbols['__image_end'] - load))
        firmware = firmware_build(open(a.firmware, 'rb').read()) if a.firmware else None
        entry = symbols['module_main' if a.firmware else 'addon_main']
        icon = symbols['addon_icon'] - load if 'addon_icon' in symbols else 0
        data = build(image, load, symbols['__memory_end'], entry, a.target, a.id, a.name, a.version, api_version(),
                     firmware, icon)
        info = check(data)
    except (ValueError, KeyError) as e:
        raise SystemExit('mkaddon: %s: %s' % (a.id, e))
    open(a.mod, 'wb').write(data)
    print('  %s %s: %d bytes in the flash, %d of RAM while open' % (a.name, a.version, info['length'],
                                                                   info['memory_size']))


if __name__ == '__main__':
    sys.exit(main())
