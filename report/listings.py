from pathlib import Path
root=Path(__file__).resolve().parents[1]
if (root/'firmware').is_dir(): root=root/'firmware'
out=Path(__file__).with_name('listings')
out.mkdir(exist_ok=True)
def extract(name,start,end=None,dest=None):
    s=(root/'Src'/name).read_text(encoding="utf-8")
    s=s[s.index(start):]
    if end:s=s[:s.index(end)]
    (out/(dest or name)).write_text(s.strip()+'\n',encoding="utf-8")
extract('main.c','#include')
extract('spi1.c','static bool write_dma_chunk','#endif')
extract('st7789.c','static bool write_bounds','bool ST7789_WritePixels')
extract('pc_monitor.c','#include')
