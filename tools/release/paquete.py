#!/usr/bin/env python3
"""Arma dist/OpenDMR-Complementos.zip: solo lo que hace falta para instalar desde el CPS (LEEME.md, y README.md en inglés,
dicen qué es cada archivo). El firmware y los complementos tienen que estar ya compilados, de la misma vez.

  python3 tools/release/paquete.py --cps opendmr-cps.html
"""
import argparse
import datetime
import os
import sys
import zipfile

import make_release as release

NAME = 'OpenDMR-Complementos'

# En el zip -> en el repositorio. Las rutas de tools/ son las que busca el CPS (js/radio/assets.js)
FILES = {
    'LEEME.md': 'LEEME.md',
    'README.md': 'LEEME.en.md',
    'opendmr.bin': 'src/build/opendmr.bin',
    'opendmr_data.bin': 'src/build/opendmr_data.bin',
    'tools/debug/updater/updater.bin': 'tools/debug/updater/updater.bin',
    'tools/backup/dumper/dumper.bin': 'tools/backup/dumper/dumper.bin',
    'idiomas/es.json': 'tools/text/languages/es.json',
    'idiomas/en.json': 'tools/text/languages/en.json',
    **{inside: source for inside, source in release.FILES.items() if inside.startswith('addons/')},
    # Las licencias piden ir con los binarios
    'licencias/OpenDMR.txt': 'LICENSE',
    'licencias/OpenDMR-terceros.txt': 'NOTICE',
    'licencias/vocoder.txt': 'vocoder/LICENSE',
    'licencias/p25.txt': 'p25/LICENSE',
    'licencias/FreeRTOS.md': 'src/freertos/LICENSE.md',
    'licencias/RobotoCondensed.txt': 'tools/fonts/ttf/OFL-RobotoCondensed.txt',
    'licencias/zonas-horarias.md': 'src/services/timezone-data/README.md',
}


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--cps', required=True, help='opendmr-cps.html')
    args = ap.parse_args()
    release.check_addons()
    os.makedirs(release.DIST, exist_ok=True)
    path = os.path.join(release.DIST, NAME + '.zip')
    with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED) as z:
        for inside, source in FILES.items():
            source = os.path.join(release.ROOT, source)
            if not os.path.exists(source):
                sys.exit('falta: %s' % source)
            z.write(source, '%s/%s' % (NAME, inside))
        z.write(args.cps, '%s/%s' % (NAME, release.CPS_FILE))
        # La primera línea la lee el CPS para mostrar la versión
        z.writestr(NAME + '/VERSION.txt', 'Pascal complementos-%s\ncommit %s\ncompilado %s UTC\n' % (
            release.git('rev-parse', '--short=7', 'HEAD'), release.git('rev-parse', 'HEAD'),
            datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d %H:%M')))
    print('%d  %s' % (os.path.getsize(path), path))


if __name__ == '__main__':
    main()
