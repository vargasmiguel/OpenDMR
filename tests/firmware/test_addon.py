"""The installable add-ons (docs/addons.md): src/services/addon.c on a simulated flash, the Tetris add-on on the PC,
the .mod files made by tools/addons/mkaddon.py and the store as tools/addons/addon_tool.py writes it."""
import re
import sys
import zlib

import pytest

from testlib import ROOT
from testlib.cc import CProgram

sys.path.insert(0, str(ROOT / 'tools' / 'addons'))
import addon_tool  # noqa: E402
import mkaddon  # noqa: E402

LOADER = CProgram('addon',
                  sources=('tools/addons/test_addon.c', 'tools/custom_data/flashsim.c', 'src/services/addon.c',
                           'src/services/crc.c', 'src/drivers/flash.c'),
                  includes=('tools/custom_data', 'addons/sdk',
                            *('src/' + d for d in ('config', 'hal', 'drivers', 'services', 'freertos/include',
                                                   'freertos/portable/CK803'))),
                  flags=('-Wno-asm-operand-widths',))  # as test_custom_data.py's
TETRIS = CProgram('addon_tetris', sources=('tools/addons/test_tetris.c', 'addons/tetris/tetris.c'),
                  includes=('addons/sdk',))


def test_loader(check_c):
    check_c(LOADER)


def test_tetris(check_c):
    check_c(TETRIS)


def mod(ident='one', size=5000, version='1.0', target=1, load=addon_tool.LOAD, memory=0):
    image = bytes((i * 13 + size) & 0xFF for i in range(size))
    return mkaddon.build(image, load, load + size + memory, load, target, ident, ident.upper(), version, (1, 1))


def test_header_is_the_firmwares():
    """the golden file in test_addon.c, which addon.c reads there"""
    text = (ROOT / 'tools' / 'addons' / 'test_addon.c').read_text(encoding='utf-8')
    golden = bytes(int(b, 16) for b in re.findall(r'0x([0-9A-F]{2}),', text.split('// golden\n')[1].split('};')[0]))
    assert golden == mkaddon.build(bytes(range(16)), 0x44400, 0x44420, 0x44404, 1, 'golden', 'Dorado ñ', '1.2', (1, 1))


def test_addresses_are_the_firmwares():
    header = (ROOT / 'src' / 'services' / 'addon.h').read_text(encoding='utf-8')
    link = (ROOT / 'addons' / 'targets' / 'dm32.ld').read_text(encoding='utf-8')
    area = re.search(r'__update_area_start = (\w+)[^;]*;', (ROOT / 'src' / 'ckcpu.ld').read_text(encoding='utf-8'))
    assert int(re.search(r'ADDON_STORE_ADDRESS (0x\w+?)u', header).group(1), 16) == addon_tool.STORE
    assert int(re.search(r'ADDON_STORE_SIZE +(0x\w+?)u', header).group(1), 16) == addon_tool.STORE_SIZE
    assert int(re.search(r'ORIGIN = (\w+)', link).group(1), 16) == addon_tool.LOAD
    assert int(re.search(r'LENGTH = (\w+)', link).group(1), 16) == addon_tool.MEMORY
    assert int(area.group(1), 16) == addon_tool.LOAD


class Flash:
    """a radio's window behind Link's three functions"""

    def __init__(self, fill=0xFF):
        self.data = bytearray([fill]) * 0x900000
        self.writes_left = None

    def read(self, address, length):
        return bytes(self.data[address:address + length])

    def sector_crc(self, address):
        return zlib.crc32(self.read(address, addon_tool.SECTOR))

    def write_sector(self, address, data):
        assert len(data) == addon_tool.SECTOR and address % addon_tool.SECTOR == 0
        if self.writes_left == 0:
            raise IOError('the cable is out')
        if self.writes_left is not None:
            self.writes_left -= 1
        self.data[address:address + len(data)] = data


def ids(store):
    return [(i['id'], i['version']) for _, i in store.scan()]


def test_install_remove():
    flash = Flash()
    store = addon_tool.Store(flash)
    store.install(mod('one'))
    store.install(mod('two', 100))
    assert ids(store) == [('one', '1.0'), ('two', '1.0')]
    store.install(mod('one', 9000, '2.0'))  # another version: beside the old one, which goes then
    assert sorted(ids(store)) == [('one', '2.0'), ('two', '1.0')]
    for address, info in store.scan():
        mkaddon.check(flash.read(address, info['length']))
    store.remove('two')
    assert ids(store) == [('one', '2.0')]
    with pytest.raises(ValueError):
        store.remove('two')
    outside = flash.data[:addon_tool.STORE] + flash.data[addon_tool.STORE + addon_tool.STORE_SIZE:]
    assert outside == b'\xFF' * len(outside)


def test_cut_off_leaves_the_old_one():
    flash = Flash()
    store = addon_tool.Store(flash)
    store.install(mod('one', 9000))
    for writes in range(3):
        flash.writes_left = writes
        with pytest.raises(IOError):
            store.install(mod('one', 9000, '2.0'))
        assert ids(store) == [('one', '1.0')]
    flash.writes_left = None
    store.install(mod('one', 9000, '2.0'))
    assert ids(store) == [('one', '2.0')]


def test_full():
    store = addon_tool.Store(Flash())
    big = addon_tool.MEMORY - 100
    for ident in ('a', 'b', 'c'):
        store.install(mod(ident, big))
    with pytest.raises(ValueError, match='no room'):
        store.install(mod('d', big))
    assert ids(store) == [('a', '1.0'), ('b', '1.0'), ('c', '1.0')]
    store.install(mod('b', big, '2.0'))  # no room for both: over the old one
    assert sorted(ids(store)) == [('a', '1.0'), ('b', '2.0'), ('c', '1.0')]


def test_other_data_is_kept():
    flash = Flash(0x55)
    store = addon_tool.Store(flash)
    with pytest.raises(ValueError, match='not empty'):
        store.install(mod())
    assert flash.data == bytearray([0x55]) * len(flash.data)
    store.install(mod(), force=True)
    assert ids(store) == [('one', '1.0')]


@pytest.mark.parametrize('data', [mod(target=2), mod(load=0x44404), mod(memory=addon_tool.MEMORY), mod()[:-1],
                                  mod()[:-1] + b'\0', b'\0' + mod()[1:], b''])
def test_refused(data):
    flash = Flash()
    with pytest.raises(ValueError):
        addon_tool.Store(flash).install(data)
    assert flash.data == bytearray([0xFF]) * len(flash.data)
