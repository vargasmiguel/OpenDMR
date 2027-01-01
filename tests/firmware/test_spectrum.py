"""The Spectrum add-on's measurements: src/services/spectrum.c on made-up passes (tools/spectrum/test_spectrum.c)"""
from testlib.cc import CProgram

SPECTRUM = CProgram('spectrum', sources=('tools/spectrum/test_spectrum.c', 'src/services/spectrum.c'),
                    includes=('src/services',))


def test_spectrum(check_c):
    check_c(SPECTRUM)
