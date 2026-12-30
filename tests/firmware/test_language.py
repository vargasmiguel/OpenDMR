"""src/services/language.c on a simulated flash: English and Spanish are offered, a Chinese file left in the radio is
not. The C test is tools/custom_data/test_language.c"""
from testlib.cc import CProgram

SRC = ('config', 'hal', 'drivers', 'services', 'app', 'ui', 'ui/text', 'graphics', 'freertos/include',
       'freertos/portable/CK803')
LANGUAGE = CProgram('language',
                    sources=('tools/custom_data/test_language.c', 'tools/custom_data/flashsim.c',
                             'src/services/language.c', 'src/services/crc.c', 'src/services/custom_data.c',
                             'src/ui/text/text_en.c', 'src/ui/text/text_keys.c', 'src/drivers/flash.c'),
                    includes=('tools/custom_data', *('src/' + d for d in SRC)),
                    flags=('-Wno-asm-operand-widths',))  # clang on arm64: see test_custom_data.py


def test_language(check_c):
    check_c(LANGUAGE)
