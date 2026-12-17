"""Render the reset, COLMOD, single pixel and frame traces used in the report."""
from pathlib import Path
import json
import sys
from html import escape

ROOT = Path(__file__).resolve().parent

def fmt(value, n=3):
    return f'{value:.{n}f}'.replace('.',',')

class Plot:
    def __init__(self, lo, hi, left=110, right=962):
        self.items = []
        self.x = lambda t: left+(right-left)*(t-lo)/(hi-lo)

    def label(self,x,y,s,size=26):
        self.items.append(f'<text x="{x:.2f}" y="{y+size*.34}" text-anchor="middle" font-family="Arial" font-size="{size}">{escape(str(s))}</text>')

    def line(self,x,y,r,b,guide=False):
        style = 'stroke="#888" stroke-width="1.4" stroke-dasharray="5 5"' if guide else 'stroke="black" stroke-width="2"'
        self.items.append(f'<path d="M{x:.2f} {y} L{r:.2f} {b}" {style}/>')

    def wave(self,name,y,start,edges):
        self.label(49,y,name)
        points = [f'M99 {y+17-34*start}']
        for t,v in edges:
            points.append(f'H{self.x(t):.2f} V{y+17-34*v}')
        self.items.append(f'<path d="{" ".join(points)} H989" fill="none" stroke="black" stroke-width="2.7"/>')

    def cell(self,a,b,y,s,shade=False,size=24):
        l,r=self.x(a),self.x(b)
        fill='#e7e7e7' if shade else 'white'
        self.items.append(f'<rect x="{l:.2f}" y="{y-22}" width="{r-l:.2f}" height="44" stroke="black" stroke-width="1.8" fill="{fill}"/>')
        self.label((l+r)/2,y,s,size)

    def axis(self,ticks,y,unit):
        self.line(99,y,989,y)
        self.label(48,y+25,'t, '+unit,23)
        for t,label in ticks:
            x=self.x(t)
            self.line(x,y-6,x,y+6)
            self.label(x,y+26,label,24)

    def save(self,out,name,h):
        svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="{h}" viewBox="0 0 1000 {h}">'
        (out/(name+'.svg')).write_text(svg+'\n'+'\n'.join(self.items)+'</svg>\n',encoding='utf8')

def reset_plot(data,out):
    low=next(t for t,v in data['reset'] if v==0)
    high=next(t for t,v in data['reset'] if t>low and v==1)
    sleep=next(i['start'] for i in data['transfers'] if i['hex']=='11')
    p=Plot(0,sleep,112,920)
    for t in (low,high,sleep):
        p.line(p.x(t),48,p.x(t),146,True)
    p.wave('RES',75,1,[(low,0),(high,1)])
    p.label((p.x(low)+p.x(high))/2,122,fmt((high-low)/1e6,1)+' мс',23)
    p.label((p.x(high)+p.x(sleep))/2,30,'Ожидание после сброса  ·  '+fmt((sleep-high)/1e6,3)+' мс')
    p.label(p.x(sleep),120,'SLPOUT',23)
    p.axis([(0,'0')]+[(t,fmt(t/1e6,1)) for t in (low,high,sleep)],147,'мс')
    p.save(out,'reset',194)

def colmod(q,out):
    a,b=q['start'],q['end']
    p=Plot(a,b,130,950)
    before,after=q['spans']
    l,r=before[1],after[0]
    for t in (a,l,r,b):
        p.line(p.x(t),44,p.x(t),338,True)
    for span,name in zip(q['spans'],['3Ah','55h']):
        p.label(p.x(sum(span)/2),23,name)
    p.label(p.x((l+r)/2),23,'Пауза  '+fmt(r-l,0)+' нс')
    p.wave('CS',76,1,[(a,0),(b,1)])
    p.wave('D/C',139,q['dc'],q['changes'])
    for name,y,v in [('SCK',203,0),('MOSI',266,q['mosi'])]:
        p.wave(name,y,v,[(t,bit) for t,key,bit in q['bits'] if key==name])
    for t,bit in zip(q['first'],'0011101001010101'):
        x=p.x(t)
        p.line(x,183,x,289,True)
        p.label(x,307,bit,21)
    p.axis([(t,fmt((t-a)/1000) if t!=a else '0') for t in (a,l,r,b)],338,'мкс')
    p.save(out,'timing',386)

def pixel_plot(group,out):
    a,b=group[0]['start'],group[-1]['end']
    p=Plot(a,b,134,945)
    cs,dc,ticks=[],[],[]
    for q,name in zip(group,['CASET','RASET','RAMWR']):
        l,r=q['start'],q['end']
        cs.extend([(l,0),(r,1)])
        dc.extend([(q['dc_time'],0),*q['changes']])
        ticks.append((l,fmt((l-a)/1000) if a!=l else '0'))
        p.label(p.x((l+r)/2),20,name)
        for t in (l,r):
            p.line(p.x(t),39,p.x(t),222,True)
        for i,((start,end),s) in enumerate(zip(q['spans'],q['hex'].split())):
            p.cell(start,end,187,s,i==0,21)
    p.wave('CS',66,1,cs)
    p.wave('D/C',126,1,dc)
    p.label(49,187,'MOSI')
    p.axis(ticks+[(b,fmt((b-a)/1000))],224,'мкс')
    p.save(out,'pixel',271)

def frame_plot(q,out):
    a,l,r,b=q['frame']
    p=Plot(a,b,110,934)
    for t in (a,r,b):
        p.line(p.x(t),38,p.x(t),209,True)
    p.wave('CS',56,0,[])
    p.wave('D/C',106,1,[])
    p.label(48,164,'SPI')
    p.cell(a,r,164,'65 535 слов   ·   '+fmt((r-a)/1e6)+' мс',False,26)
    p.cell(r,b,164,'11 265',True,24)
    p.label((p.x(r)+p.x(b))/2,124,fmt((b-r)/1e6)+' мс',21)
    p.label(521,17,'Передача 76 800 слов RGB565')
    p.axis([(a,'0'),(r,fmt((r-a)/1e6)),(b,fmt((b-a)/1e6))],209,'мс')
    p.save(out,'dma',257)

def generate(source=ROOT/'traces/demo.json',out=ROOT/'figures'):
    data=json.loads(source.read_text())
    tx=data['transfers']
    cmd=next((q for q in tx if q['hex']=='3A 55'),None)
    pixel=next((tx[i:i+3] for i in range(len(tx)-2) if
               [q['hex'] for q in tx[i:i+3]]==['2A 00 00 00 00','2B 00 00 00 00','2C F8 00']),None)
    frame=next((q for q in tx if 'frame' in q),None)
    out.mkdir(exist_ok=True,parents=True)
    if source == ROOT/'traces/demo.json' and not (cmd and pixel and frame):
        raise ValueError('The report needs a complete Demo capture')
    if any(v==0 for t,v in data['reset']) and any(q['hex']=='11' for q in tx):
        reset_plot(data,out)
    if cmd:
        colmod(cmd,out)
    if pixel:
        pixel_plot(pixel,out)
    if frame:
        frame_plot(frame,out)

if __name__=='__main__':
    if len(sys.argv) not in (1,3):
        raise SystemExit('Usage: timing.py [decoded.json output-directory]')
    generate(*map(Path,sys.argv[1:]))
