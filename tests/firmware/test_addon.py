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


BUILD = 0x12345678


def mod(ident='one', size=5000, version='1.0', target=1, load=addon_tool.LOAD, memory=0, firmware=None):
    image = bytes((i * 13 + size) & 0xFF for i in range(size))
    return mkaddon.build(image, load, load + size + memory, load, target, ident, ident.upper(), version, (1, 1),
                        firmware)


def test_header_is_the_firmwares():
    """the golden file in test_addon.c, which addon.c reads there"""
    text = (ROOT / 'tools' / 'addons' / 'test_addon.c').read_text(encoding='utf-8')
    golden = bytes(int(b, 16) for b in re.findall(r'0x([0-9A-F]{2}),', text.split('// golden\n')[1].split('};')[0]))
    assert golden == mkaddon.build(bytes(range(16)), 0x44400, 0x44420, 0x44404, 1, 'golden', 'Dorado ñ', '1.2', (1, 1))


def test_addresses_are_the_firmwares():
    header = (ROOT / 'src' / 'services' / 'addon.h').read_text(encoding='utf-8')
    link = (ROOT / 'addons' / 'targets' / 'dm32.ld').read_text(encoding='utf-8')
    firmware = (ROOT / 'src' / 'ckcpu.ld').read_text(encoding='utf-8')
    assert int(re.search(r'ADDON_STORE_ADDRESS (0x\w+?)u', header).group(1), 16) == addon_tool.STORE
    assert int(re.search(r'ADDON_STORE_SIZE +(0x\w+?)u', header).group(1), 16) == addon_tool.STORE_SIZE
    for text, load, memory in (
            (link, addon_tool.LOAD, addon_tool.MEMORY),
            ((ROOT / 'src' / 'modules' / 'area.ld').read_text(encoding='utf-8'), addon_tool.LOAD, addon_tool.MEMORY),
            ((ROOT / 'src' / 'modules' / 'overlay.ld').read_text(encoding='utf-8'), addon_tool.HEAVY,
             addon_tool.HEAVY_MEMORY)):
        assert int(re.search(r'ORIGIN = (\w+)', text).group(1), 16) == load
        assert int(re.search(r'LENGTH = (\w+)', text).group(1), 16) == memory
    places = {name: int(re.search(name + r' = (0x\w+)', firmware).group(1), 16)
              for name in ('__addon_area_start', '__update_area_start', '__update_area_end')}
    assert places['__addon_area_start'] == addon_tool.LOAD
    assert places['__update_area_start'] == addon_tool.HEAVY == addon_tool.LOAD + addon_tool.MEMORY
    assert places['__update_area_end'] == addon_tool.HEAVY + addon_tool.HEAVY_MEMORY


class Flash:
    """a radio's window behind Link's three functions"""

    def __init__(self, fill=0xFF):
        self.data = bytearray([fill]) * 0x900000
        self.writes_left = None

    def read(self, address, length):
        return bytes(self.data[address:address + length])

    def firmware_build(self):
        return BUILD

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
    store.remove('one')
    assert store.is_blank()  # the next install doesn't take it for another program's data
    store.install(mod('three', firmware=BUILD))
    store.install(mod('large', 30000, load=addon_tool.HEAVY, memory=20000, firmware=BUILD))
    assert ids(store) == [('three', '1.0'), ('large', '1.0')]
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
    big = addon_tool.HEAVY_MEMORY - 100

    def large(ident, version='1.0'):
        return mod(ident, big, version, load=addon_tool.HEAVY)
    for ident in ('a', 'b', 'c'):
        store.install(large(ident))
    with pytest.raises(ValueError, match='no room'):
        store.install(large('d'))
    assert ids(store) == [('a', '1.0'), ('b', '1.0'), ('c', '1.0')]
    store.install(large('b', '2.0'))  # no room for both: over the old one
    assert sorted(ids(store)) == [('a', '1.0'), ('b', '2.0'), ('c', '1.0')]


def test_other_data_is_kept():
    flash = Flash(0x55)
    store = addon_tool.Store(flash)
    with pytest.raises(ValueError, match='not empty'):
        store.install(mod())
    assert flash.data == bytearray([0x55]) * len(flash.data)
    store.install(mod(), force=True)
    assert ids(store) == [('one', '1.0')]


@pytest.mark.parametrize('data', [mod(target=2), mod(load=0x44404), mod(memory=addon_tool.MEMORY), mod(firmware=BUILD + 1),
                                  mod()[:-1],
                                  mod()[:-1] + b'\0', b'\0' + mod()[1:], b''])
def test_refused(data):
    flash = Flash()
    with pytest.raises(ValueError):
        addon_tool.Store(flash).install(data)
    assert flash.data == bytearray([0xFF]) * len(flash.data)


def test_icon():
    """where the icon is in the image, from the field the firmware reads; every add-on of ours has one"""
    info = mkaddon.parse(mkaddon.build(bytes(2000), 0, 2000, 0, 1, 'one', 'One', '1.0', (1, 1), icon=1200))
    assert (info['icon'], info['length']) == (1200, 2128)
    assert mkaddon.parse(mod())['icon'] == 0
    names = re.search(r'^MODULES := (.*)$', (ROOT / 'src/modules/modules.mk').read_text(encoding='utf-8'), re.M)
    files = [ROOT / 'src/modules/icons' / (name + '.c') for name in names.group(1).split()]
    files += [folder.parent / 'icon.c' for folder in ROOT.glob('addons/*/addon.mk')]
    for path in files:
        levels = re.findall(r'0x[0-9A-F]{2},', path.read_text(encoding='utf-8'))
        assert len(levels) == 800 and set(levels) != {'0x00,'}, path
