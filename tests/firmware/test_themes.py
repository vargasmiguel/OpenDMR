"""src/graphics/theme.c and the theme choice of src/services/display.c on a simulated flash: Pascal Noche where none
was chosen or the retired Peperina was, hidden by the CPS as any other, and auto with the user's own themes first. The C test is tools/custom_data/test_themes.c"""
from testlib.cc import CProgram

SRC = ('config', 'hal', 'drivers', 'services', 'app', 'ui', 'ui/text', 'graphics', 'freertos/include',
       'freertos/portable/CK803')
THEMES = CProgram('themes',
                  sources=('tools/custom_data/test_themes.c', 'tools/custom_data/flashsim.c', 'src/graphics/theme.c',
                           'src/graphics/themes/themes.c', 'src/graphics/themes/deep_sea.c',
                           'src/graphics/themes/sunlight.c', 'src/graphics/themes/clear_sky.c',
                           'src/graphics/themes/graphite.c', 'src/graphics/themes/night_amber.c',
                           'src/graphics/themes/high_contrast.c', 'src/graphics/themes/pascal_night.c',
                           'src/graphics/themes/pascal_day.c',
                           'src/services/display.c', 'src/services/custom_data.c', 'src/drivers/flash.c'),
                  includes=('tools/custom_data', *('src/' + d for d in SRC)),
                  flags=('-Wno-asm-operand-widths',))  # clang on arm64: see test_custom_data.py


def test_themes(check_c):
    check_c(THEMES)
