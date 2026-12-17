"""Convert the display buffer produced by docs/animation/capture.c to SVG."""
from collections import defaultdict
from itertools import groupby
from pathlib import Path
import struct
import sys

W, H = 240, 320


def translated_labels():
    """Russian annotations for the report only, in display coordinates."""
    items = ['<g font-family="Arial" text-anchor="middle">']
    def caption(x,y,w,h,label,size,ink='white',bg='#101010'):
        items.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{bg}"/>')
        items.append(f'<text x="{x+w/2}" y="{y+h/2+size*.34}" font-size="{size}" fill="{ink}">{label}</text>')
    for x,label in [(14,'Контур'),(134,'Заливка')]:
        caption(x,39,92,21,label,14,'white','black')
    caption(14,202,170,20,'Треугольный сигнал',15,'#00ff00','black')
    caption(548,5,131,24,'Монитор ПК',19)
    caption(701,6,54,23,'Связь',13)
    for x,label in [(538,'ЦП'),(650,'ОЗУ')]:
        caption(x,44,26,21,label,12)
    for y,label in [(192,'Диск'),(228,'Приём'),(264,'Отдача'),(300,'Время')]:
        caption(547,y-10,51,20,label,13,'#acb6d5')
    caption(615,217,137,23,'3,3 МБ/с',18)
    caption(615,253,137,23,'248 КБ/с',18)
    return ''.join(items+['</g>'])

def render(source, dest):
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="756" height="320" viewBox="0 0 756 320">']
    for offset, mode, frame in [(0,'demo',34),(258,'demo',39),(516,'monitor',13)]:
        with (source / (mode+'.raw')).open('rb') as f:
            f.seek(frame*W*H*2)
            pixels = struct.unpack('<76800H', f.read(W*H*2))
        svg.append(f'<g transform="translate({offset},0)" shape-rendering="crispEdges"><rect width="240" height="320" fill="black"/>')
        paths = defaultdict(list)
        for y in range(H):
            x = 0
            for c, run in groupby(pixels[y*W:(y+1)*W]):
                length = sum(1 for _ in run)
                if c:
                    paths[c].append(f'M{x} {y}h{length}v1h-{length}z')
                x += length
        for c, runs in paths.items():
            r,g,b = (c>>11)*255//31, ((c>>5)&63)*255//63, (c&31)*255//31
            svg.append(f'<path fill="#{r:02x}{g:02x}{b:02x}" d="{"".join(runs)}"/>')
        svg.append('</g>')
    dest.write_text('\n'.join(svg+[translated_labels(),'</svg>']), encoding='utf8')

if __name__ == '__main__':
    render(Path(sys.argv[1]), Path(__file__).parent/'figures/screens.svg')

