"""Extract complete ST7789 transactions from scalar mode 0 VCD traces."""
import json
import re
import sys
import gzip
import lzma
from array import array
from pathlib import Path

NAMES = ['CS','DC','SCK','MOSI','RES']
ALIASES = dict(zip(['PA4','PB0','PA5','PA7','PB1'],NAMES))
ALIASES.update({f'D{i}':name for i,name in enumerate(NAMES)})
ALIASES.update({'D/C':'DC','SCL':'SCK','SDA':'MOSI','RST':'RES'})

def events(stream):
    header = ''
    for line in stream:
        header += line
        if '$enddefinitions' in line:
            break
    scale = re.search(r'\$timescale\s*(\d+)\s*([fpnum]?s)',header)
    if not scale:
        raise ValueError('Missing VCD timescale')
    factor = int(scale[1])*dict(fs=1e-6,ps=.001,ns=1,us=1000,ms=1e6,s=1e9)[scale[2]]
    ids = {}
    for symbol,name in re.findall(r'\$var\s+\S+\s+1\s+(\S+)\s+(\S+)',header):
        name = name.upper()
        ids[symbol] = ALIASES.get(name,name)
    missing = set(NAMES)-set(ids.values())
    if missing:
        raise ValueError(f'Missing channels: {missing}')
    now = 0
    for line in stream:
        line = line.strip()
        if line.startswith('#'):
            now = round(int(line[1:])*factor,6)
        elif line and line[0] in '01xzXZ' and line[1:] in ids:
            yield now,ids[line[1:]],int(line[0]) if line[0] in '01' else None

def decode(stream):
    state = {}
    reset, transfers = [], []
    active = None
    dc_time = None
    for t,name,v in events(stream):
        previous = state.get(name)
        state[name] = v
        if v == previous:
            continue
        if name == 'DC':
            dc_time = t
        if name == 'RES':
            reset.append([t,v])
        if name == 'CS' and v == 0:
            active = dict(start=t,dc_time=dc_time,mosi=state.get("MOSI"),dc=state.get('DC'),changes=[],bits=[])
            rises,falls = array('d'),array('d')
            data = bytearray()
            value = 0
        if active is None:
            continue
        if name == 'DC':
            active['changes'].append([t,v])
        if name in ('SCK','MOSI','DC') and len(rises)<=16:
            active['bits'].append([t,name,v])
        if name == 'SCK' and v == 1:
            if previous != 0 or state.get('MOSI') is None or state.get('DC') is None:
                raise ValueError(f'Undefined SPI input at {t} ns')
            rises.append(t)
            if state['DC'] != int(len(rises)>8):
                raise ValueError(f'Unexpected D/C at {t} ns')
            value = (value<<1)|state['MOSI']
            if len(rises)%8 == 0:
                data.append(value)
                value = 0
        elif name == 'SCK' and v == 0 and previous == 1:
            falls.append(t)
        elif name == 'CS' and v == 1:
            if rises:
                if len(rises)%8 or len(falls)!=len(rises):
                    raise ValueError(f'Incomplete byte at {t} ns')
                active.update(end=t,count=len(data),hex=data[:16].hex(' ').upper(),
                              first=list(rises[:16]),last=falls[-1],
                              spans=[[rises[i],falls[i+7]] for i in range(0,min(128,len(rises)),8)])
                if len(data)==153601 and data[0]==44:
                    cut = 8+65535*16
                    active.update(frame=[rises[8],falls[cut-1],rises[cut],falls[-1]],
                                  uniform=data[1:]==data[1:3]*76800)
                transfers.append(active)
            active = None
    return dict(reset=reset,transfers=transfers)

if __name__ == '__main__':
    source,dest = map(Path,sys.argv[1:])
    with (gzip.open if source.suffix=='.gz' else lzma.open if source.suffix=='.xz' else open)(source,'rt',encoding='utf8') as f:
        result = decode(f)
    if not result['transfers']:
        raise ValueError('No complete SPI transactions')
    dest.write_text(json.dumps(result,indent=1),encoding='utf8')
    for item in result['transfers'][:30]:
        print(item['start'],item['end'],item['hex'],item.get('frame',''))
