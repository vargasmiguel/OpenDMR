"""manual.html -> README.md, el mismo manual para leerlo en GitHub: python3 docs/manual-complementos/hacer_md.py
(necesita beautifulsoup4). Se edita manual.html; README.md sale de él, igual que el PDF."""
import os
import re

from bs4 import BeautifulSoup, NavigableString

HERE = os.path.dirname(os.path.abspath(__file__))
RADIO, WIDE = 240, 760  # ancho de las pantallas del radio y de las capturas del CPS


def inline(node):
    out = ''
    for c in node.children:
        if isinstance(c, NavigableString):
            out += re.sub(r'\s+', ' ', str(c)).replace('*', r'\*')
        elif c.name == 'b':
            out += '**%s**' % inline(c).strip()
        elif c.name == 'code':
            out += '`%s`' % c.get_text()
        elif c.name == 'a':
            out += '[%s](%s)' % (inline(c), c['href'])
        elif c.name == 'br':
            out += '<br>'
        else:
            out += inline(c)
    return out


def image(fig, width):
    img = fig.find('img')
    cap = fig.find('figcaption')
    alt = cap.get_text(' ', strip=True) if cap else NAMES[img['src']]
    return '<img src="%s" width="%d" alt="%s">' % (img['src'], width, alt), cap


NAMES = {'img/cps-idiomas.png': 'La página Idiomas del CPS', 'img/display.png': 'El tema, en Opc. pantalla',
         'img/hola.png': 'El complemento de ejemplo abierto'}


def figures(figs):
    cells = [image(f, RADIO if len(figs) < 4 else 200) for f in figs]
    out = '<table><tr>\n' + ''.join('<td>%s</td>\n' % i for i, _ in cells) + '</tr>'
    if any(c for _, c in cells):
        out += '<tr>\n' + ''.join('<td>%s</td>\n' % (c.decode_contents() if c else '') for _, c in cells) + '</tr>'
    return [out + '</table>']


def table(t):
    rows = [[inline(c).strip().replace('|', r'\|') for c in r.find_all(['td', 'th'])] for r in t.find_all('tr')]
    line = lambda r: '| ' + ' | '.join(r) + ' |'
    return ['\n'.join([line(rows[0]), '|' + '---|' * len(rows[0])] + [line(r) for r in rows[1:]])]


def blocks(node):
    out = []
    for c in node.children:
        if isinstance(c, NavigableString):
            continue
        cls = c.get('class', [])
        if c.name == 'h2':
            out.append('### ' + inline(c).strip())
        elif c.name == 'p':
            out.append(inline(c).strip())
        elif c.name in ('ul', 'ol'):
            mark = (lambda i: '- ') if c.name == 'ul' else (lambda i: '%d. ' % (i + 1))
            out.append('\n'.join(mark(i) + inline(li).strip() for i, li in enumerate(c.find_all('li'))))
        elif c.name == 'table':
            out += table(c)
        elif c.name == 'pre':
            code = c.get_text()
            lang = 'c' if '#include' in code else ('make' if ':=' in code else 'sh')
            out.append('```%s\n%s\n```' % (lang, code))
        elif 'note' in cls:
            body = ['**%s**' % inline(c.b).strip()] + [inline(p).strip() for p in c.find_all('p')]
            if body[1][0].islower():  # la frase sigue desde el título
                body[:2] = [' '.join(body[:2])]
            out.append('> [!%s]\n> %s' % ('WARNING' if 'warn' in cls else 'NOTE', '\n>\n> '.join(body)))
        elif 's' in cls or 'side' in cls or (c.name == 'div' and 'r' in cls):
            at = len(out) - 1 if out and re.fullmatch(r'\*\*[^*]+\*\*', out[-1]) else len(out)  # no entre un título y lo suyo
            out[at:at] = figures(c.find_all('figure'))
        elif c.name == 'figure':
            img, cap = image(c, WIDE)
            out.append(img + ('\n\n*%s*' % inline(cap).strip() if cap else ''))
        elif c.name == 'div':
            out += blocks(c)
    return out


def main():
    soup = BeautifulSoup(open(os.path.join(HERE, 'manual.html'), encoding='utf-8'), 'html.parser')
    pages = soup.find_all('section')
    cover, idea, chapters = pages[0], pages[1], pages[2:]
    out = ['# ' + cover.h1.get_text(), inline(cover.p).strip(), '[Descargar en PDF](OpenDMR-Complementos-manual.pdf)']
    cover_figs = cover.find_all('figure')
    for f, name in zip(cover_figs, ('La pantalla de inicio', 'Complementos', 'El pase de un satélite')):
        NAMES[f.img['src']] = name
    out += figures(cover_figs)
    out.append(inline(cover.find(class_='b')).strip())
    titles = [c['data-t'] for c in chapters]
    slug = lambda s: re.sub(r'[^\w -]', '', s.lower()).replace(' ', '-')
    toc = '\n'.join('%d. [%s](#%s)' % (i + 1, t, slug('%d. %s' % (i + 1, t))) for i, t in enumerate(titles))
    first = blocks(idea)
    at = next(i for i, b in enumerate(first) if b == '### Contenido')
    out += ['## La idea'] + first[:at] + ['## Contenido', toc]
    for i, (t, c) in enumerate(zip(titles, chapters)):
        out += ['## %d. %s' % (i + 1, t)] + blocks(c)
    with open(os.path.join(HERE, 'README.md'), 'w', encoding='utf-8') as f:
        f.write('\n\n'.join(b for b in out if b) + '\n')


main()
