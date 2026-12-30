#!/usr/bin/env python3
"""Arma la rama publicado: los archivos de dist/OpenDMR-Complementos.zip sueltos, para que el CPS cargue la última versión
desde raw.githubusercontent.com (el navegador no puede leer los archivos de una release).

  python3 tools/release/publicado.py --version paquete-12 --anterior DIST/anterior DIST/publicado

Deja paquete.json (qué versión es y el tamaño y SHA-256 de cada archivo), la carpeta de esa versión y la de la anterior,
porque raw guarda copias unos minutos y alguien puede tener todavía el paquete.json viejo.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import sys
import zipfile

import make_release as release
from paquete import NAME

SKIP = {'LEEME.md', 'README.md', release.CPS_FILE}  # el CPS ya está abierto; las guías no se instalan
VERSION = re.compile(r'paquete-\d+$')
README = '''# Pascal: archivos de la última versión / files of the latest version

Esta rama la escribe GitHub Actions en cada versión y de ella lee el CPS. Para descargar todo junto:
[OpenDMR-Complementos.zip](https://github.com/%(repo)s/releases/latest/download/OpenDMR-Complementos.zip).
El código está en la rama [complementos](https://github.com/%(repo)s/tree/complementos) y las licencias en
[%(version)s/licencias](%(version)s/licencias). Uso no comercial.

GitHub Actions writes this branch for each version, and the CPS reads from it. To download everything together use the
zip above. The source is in the branch `complementos`, the licences in `%(version)s/licencias`. Non-commercial use.
'''


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--version', required=True, help='paquete-N')
    ap.add_argument('--anterior', help='una copia de la rama publicado actual')
    ap.add_argument('--repo', default='vargasmiguel/OpenDMR')
    ap.add_argument('--zip', default=os.path.join(release.DIST, NAME + '.zip'))
    ap.add_argument('out')
    args = ap.parse_args()
    if not VERSION.match(args.version):
        sys.exit('--version: se espera paquete-N')
    if os.path.exists(args.out):
        sys.exit('ya existe: %s' % args.out)

    files = []
    with zipfile.ZipFile(args.zip) as z:
        for info in sorted(z.infolist(), key=lambda i: i.filename):
            path = info.filename[len(NAME) + 1:]
            if path in SKIP:
                continue
            data = z.read(info)
            target = os.path.join(args.out, args.version, path)
            os.makedirs(os.path.dirname(target), exist_ok=True)
            with open(target, 'wb') as f:
                f.write(data)
            files.append({'ruta': path, 'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()})
        version = z.read(NAME + '/VERSION.txt').decode()

    old = os.path.join(args.anterior, 'paquete.json') if args.anterior else ''
    if os.path.exists(old):
        with open(old, encoding='utf-8') as f:
            folder = json.load(f)['carpeta']
        if VERSION.match(folder) and folder != args.version:
            shutil.copytree(os.path.join(args.anterior, folder), os.path.join(args.out, folder))

    index = {'formato': 1, 'version': args.version, 'carpeta': args.version,
             'commit': re.search(r'^commit (\w+)$', version, re.M).group(1),
             'compilado': re.search(r'^compilado (.+)$', version, re.M).group(1), 'archivos': files}
    with open(os.path.join(args.out, 'paquete.json'), 'w', encoding='utf-8') as f:
        json.dump(index, f, ensure_ascii=False, indent=1)
        f.write('\n')
    with open(os.path.join(args.out, 'README.md'), 'w', encoding='utf-8') as f:
        f.write(README % {'repo': args.repo, 'version': args.version})
    print('%s: %d archivos' % (args.version, len(files)))


if __name__ == '__main__':
    main()
