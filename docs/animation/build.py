"""Generate GitHub previews from the RGB565 streams written by capture.c."""
from pathlib import Path
import os
from PIL import Image

os.chdir(Path(__file__).resolve().parent)
for k,name in enumerate(("demo","monitor")):
    raw=Path(name+".raw").read_bytes()
    size=240*320*2
    assert len(raw)==size*(76 if not k else 25)
    frames=[Image.frombytes("RGB",(240,320),raw[i:i+size],"raw","BGR;16")
            for i in range(0,len(raw),size)]
    durations=[100 if k==0 else 1000]*len(frames)
    if not k:
        durations[34]+=500
    gif=Path(name+".gif")
    frames[0].save(gif,save_all=True,append_images=frames[1:],duration=durations,
                   loop=0,disposal=1,optimize=False)
