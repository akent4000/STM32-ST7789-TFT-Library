"""Regression check of the stored VCD traces and the four published SVGs."""
from pathlib import Path
import io
import json
import lzma
import tempfile
from decode import decode
from timing import generate, ROOT

with tempfile.TemporaryDirectory() as work:
    for mode in ('demo','monitor'):
        path = ROOT/'traces'/mode
        with lzma.open(path.with_suffix('.vcd.xz'),'rt') as f:
            data = decode(f)
        summary = json.loads(path.with_suffix('.json').read_text())
        tx = data['transfers']
        assert summary['reset']==data['reset']
        assert summary['transfers']==tx[:len(summary['transfers'])]
        assert [x['hex'] for x in tx[:5]]==['11','3A 55','36 00','21','29']
        assert data['reset'][2][0]-data['reset'][1][0]==21000000
        assert tx[1]['spans'][1][0]-tx[1]['spans'][0][1]==967
        if mode=='demo':
            assert tx[7]['uniform'] and tx[7]['count']==153601
            assert tx[31]['end']-tx[29]['start']==13400
        folder = Path(work)/mode
        source = folder.with_suffix('.json')
        source.write_text(json.dumps(data))
        generate(source,folder)
        for name in (['reset','timing','pixel','dma'] if mode=='demo' else ['timing']):
            assert (folder/(name+'.svg')).read_text()==(ROOT/'figures'/(name+'.svg')).read_text()
        print(mode,len(tx),'complete CS intervals, SVG check OK')

# Multiline VCD timescale and Wokwi channel names.
header = '$timescale\n 1 ps\n$end\n' + ''.join(
    f'$var wire 1 {key} D{i} $end\n' for i,key in enumerate('abcde'))
bits = ''.join(f'#{i*2000+1000}\n{bit}d\n1c\n#{i*2000+2000}\n0c\n'
               for i,bit in enumerate('00101100'))
fixture = header+'$enddefinitions $end\n1a\n0b\n0c\n1e\n0a\n'+bits+'1a\n'
packet = decode(io.StringIO(fixture))['transfers'][0]
assert packet['hex']=='2C' and packet['end']==16
try:
    decode(io.StringIO(fixture.replace('1c\n','',1)))
except ValueError:
    pass
else:
    raise AssertionError('Incomplete byte accepted')
