#!/usr/bin/env python3
"""The radio's installed add-ons (docs/addons.md) over the programming cable:

    py tools/addons/addon_tool.py COM23 list
    py tools/addons/addon_tool.py COM23 backup store.bin         the whole store as it is now
    py tools/addons/addon_tool.py COM23 install tetris.mod [more.mod ...]
    py tools/addons/addon_tool.py COM23 remove tetris
    py tools/addons/addon_tool.py COM23 --baud 375000 install tetris.mod

The radio needs a firmware with add-ons (Tools -> Add-ons). Nothing but the add-ons' store is written: 256 KB of the
data flash, src/services/addon.h ADDON_STORE_ADDRESS. The first install looks whether something else is there, and
stops if so: make the backup, then install with --force.

--baud: as tools/lang/lang_tool.py's. The radio's side: 'R' area 1, 'X' and 'D' 'K' on window addresses
(src/services/cable_link.c).
"""
import argparse
import os
import struct
import sys
import time
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', 'common'))
import cable_speed  # noqa: E402
import mkaddon  # noqa: E402

SECTOR = 4096
STORE = 0x4BF000  # window addresses, as src/services/addon.h
STORE_SIZE = 0x40000
TARGET = 1        # addon_api.h ADDON_TARGET_DM32
LOAD = 0x3F400    # addons/targets/dm32.ld, src/modules/area.ld: the add-ons' own RAM
MEMORY = 0x5000
HEAVY = 0x44400   # src/modules/overlay.ld: the overlay RAM, the large receivers
HEAVY_MEMORY = 0x12B24
AREA_FLASH = 1
CHUNK = 1024


class Link:
    def __init__(self, port, baud='auto'):
        import serial
        self.p = serial.Serial(port, cable_speed.BAUD, timeout=0.2)
        self.baud = baud
        self.fast = False
        time.sleep(0.1)
        self.p.reset_input_buffer()
        if baud != 'auto':
            print('link at %d baud' % cable_speed.start(self.p, baud, self.check))
            self.fast = True

    def close(self):
        try:
            self.p.reset_input_buffer()
            self.p.write(bytes([0x43, 5]))  # the radio's CPS screen closed, as the CPS does at the end
            self.p.read(1)
            cable_speed.speed_down(self.p)
        finally:
            self.p.close()

    def check(self):
        try:
            self.sector_crc(STORE, 0.5)
            return True
        except IOError:
            return False

    def _receive(self, n, timeout=3.0):
        buf = b''
        end = time.time() + timeout
        while len(buf) < n and time.time() < end:
            buf += self.p.read(n - len(buf))
            if buf[:1] == b'-':
                raise IOError('refused')
        if len(buf) < n:
            raise IOError('no reply')
        return buf

    def read(self, address, length):
        out = b''
        while length > 0:
            n = min(length, CHUNK)
            self.p.write(struct.pack('>cBIH', b'R', AREA_FLASH, address, n))
            head = self._receive(3)
            got = (head[1] << 8) | head[2]
            if head[:1] != b'R' or not 0 < got <= n:
                raise IOError('bad reply to a read')
            out += self._receive_data(got)
            address += got
            length -= got
        return out

    def _receive_data(self, n):
        """n bytes of data: a '-' first is one of them, not a refusal"""
        buf = b''
        end = time.time() + 3.0
        while len(buf) < n and time.time() < end:
            buf += self.p.read(n - len(buf))
        if len(buf) < n:
            raise IOError('no reply')
        return buf

    def _expect(self, request, reply):
        self.p.write(request)
        if self._receive(len(reply)) != reply:
            raise IOError('bad reply to %r' % request[:2])

    def sector_crc(self, address, timeout=3.0):
        self.p.write(b'DK' + struct.pack('>I', address))
        r = self._receive(6, timeout)
        return struct.unpack('>I', r[2:])[0]

    def firmware_build(self):
        """the build of the radio's firmware, which its native add-ons must have; None: a firmware without them"""
        for _ in range(3):
            try:
                self.p.write(b'DA')
                r = self._receive(42, 1.0)
                if r[:2] == b'DA':
                    return struct.unpack_from('<4H4I', r, 2)[6]
            except IOError as e:
                if str(e) == 'refused':
                    return None
                self.p.reset_input_buffer()
        raise IOError('no reply')

    def write_sector(self, address, data):
        if not self.fast:
            self.fast = True
            print('link at %d baud' % cable_speed.start(self.p, self.baud, self.check))
        for attempt in range(6):
            try:
                self._expect(bytes([0x58, 1]) + (address // SECTOR).to_bytes(3, 'big'), b'X\x01')
                for off in range(0, SECTOR, CHUNK):
                    self._expect(bytes([0x58, 2]) + struct.pack('>IH', address + off, CHUNK) + data[off:off + CHUNK],
                                 b'X\x02')
                self._expect(bytes([0x58, 3]), b'X\x03')
                if self.sector_crc(address) == zlib.crc32(data):
                    return
                raise IOError('read back different')
            except IOError as e:
                print('  sector 0x%06X: %s, again' % (address, e))
                time.sleep(0.3)
                self.p.reset_input_buffer()
                if (attempt % 2 == 1) and (self.baud == 'auto') and (self.p.baudrate != cable_speed.BAUD):
                    print('  link at %d baud' % cable_speed.slower(self.p, self.baud, self.check))
        raise IOError('sector 0x%06X not written' % address)


def sectors(length):
    return (length + SECTOR - 1) // SECTOR


class Store:
    """The add-ons' area over a link: read(address, length), write_sector(address, data), sector_crc(address)"""

    def __init__(self, link):
        self.link = link

    def write(self, address, data):
        """whole sectors, the store's only"""
        if address % SECTOR or len(data) % SECTOR or address < STORE or address + len(data) > STORE + STORE_SIZE:
            raise AssertionError('a write outside the add-on store')
        for off in range(0, len(data), SECTOR):
            self.link.write_sector(address + off, data[off:off + SECTOR])

    def scan(self):
        """[(address, info)], as addon_scan() of the firmware"""
        found = []
        at = STORE
        while at < STORE + STORE_SIZE:
            step = 1
            try:
                info = mkaddon.parse(self.link.read(at, mkaddon.HEADER_SIZE))
                if 0 < info['image_size'] and at + info['length'] <= STORE + STORE_SIZE:
                    found.append((at, info))
                    step = sectors(info['length'])
            except ValueError:
                pass
            at += step * SECTOR
        return found

    def is_blank(self):
        blank = zlib.crc32(b'\xFF' * SECTOR)
        return all(self.link.sector_crc(STORE + off) == blank for off in range(0, STORE_SIZE, SECTOR))

    @staticmethod
    def room(found, length):
        """an address with room for length bytes between those found, or None"""
        at = STORE
        for address, info in found + [(STORE + STORE_SIZE, None)]:
            if at + (sectors(length) * SECTOR) <= address:
                return at
            if info:
                at = address + (sectors(info['length']) * SECTOR)
        return None

    def erase(self, address, info):
        """its header first: without it the rest is not looked at. The rest too, or the store would not look empty"""
        for i in range(sectors(info['length'])):
            self.write(address + (i * SECTOR), b'\xFF' * SECTOR)

    def install(self, data, force=False):
        info = mkaddon.check(data)
        room = {LOAD: MEMORY, HEAVY: HEAVY_MEMORY}.get(info['load'], 0)
        if info['target'] != TARGET or info['memory_size'] > room:
            raise ValueError('%s is not for this radio' % info['name'])
        if info['native'] and info['firmware_build'] != self.link.firmware_build():
            raise ValueError('%s is of another build of the firmware: write the opendmr.bin and opendmr_data.bin that '
                             'came with it first' % info['name'])
        found = self.scan()
        if not found and not force and not self.is_blank():
            raise ValueError('the add-on store is not empty but has no add-ons: data of another program may be '
                             'there. Keep it with "backup", then install with --force')
        old = [(a, i) for a, i in found if i['id'] == info['id']]
        address = self.room(found, len(data))
        if address is None:  # no room beside the version there now: over it
            for a, i in old:
                self.erase(a, i)
            old = []
            address = self.room(self.scan(), len(data))
        if address is None:
            raise ValueError('no room for %s: remove another add-on first' % info['name'])
        padded = data + (b'\xFF' * (-len(data) % SECTOR))
        self.write(address + SECTOR, padded[SECTOR:])
        self.write(address, padded[:SECTOR])  # the header last: cut off half way, it isn't there
        for a, i in old:
            self.erase(a, i)
        return address, info

    def remove(self, ident):
        gone = [(a, i) for a, i in self.scan() if i['id'] == ident]
        if not gone:
            raise ValueError('%s is not installed' % ident)
        for a, i in gone:
            self.erase(a, i)
        return gone[0][1]


def cmd_list(store):
    used = 0
    for address, i in store.scan():
        used += sectors(i['length'])
        print('%-12s %s %s: %d bytes at 0x%06X, %d of RAM while open, API %d.%d' % (
            i['id'], i['name'], i['version'], i['length'], address, i['memory_size'], *i['api']))
    print('%d of %d KB used' % (used * SECTOR // 1024, STORE_SIZE // 1024))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('port')
    p.add_argument('--baud', type=cable_speed.parse_baud, default='auto')
    p.add_argument('command', choices=('list', 'install', 'remove', 'backup'))
    p.add_argument('what', nargs='*', help='.mod files (install), ids (remove), a new file (backup)')
    p.add_argument('--force', action='store_true', help='install over data that is not an add-on')
    a = p.parse_args()
    if (a.command != 'list') and not a.what:
        p.error('%s what?' % a.command)
    if a.command == 'backup' and (len(a.what) != 1 or os.path.exists(a.what[0])):
        p.error('backup: one new file')
    files = [open(f, 'rb').read() for f in a.what] if a.command == 'install' else []
    link = Link(a.port, a.baud)
    try:
        store = Store(link)
        if a.command == 'list':
            cmd_list(store)
        elif a.command == 'install':
            for data in files:
                address, info = store.install(data, a.force)
                print('%s %s installed at 0x%06X' % (info['name'], info['version'], address))
        elif a.command == 'remove':
            for ident in a.what:
                print('%s removed' % store.remove(ident)['name'])
        else:
            content = link.read(STORE, STORE_SIZE)
            with open(a.what[0], 'xb') as f:
                f.write(content)
            print('%d KB kept in %s' % (len(content) // 1024, a.what[0]))
    except (IOError, ValueError) as e:
        raise SystemExit(str(e))
    finally:
        link.close()


if __name__ == '__main__':
    main()
