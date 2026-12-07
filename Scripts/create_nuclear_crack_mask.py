"""Create a small deterministic shader-data mask; never edits the supplied albedo."""
from pathlib import Path
import math
import random
import struct
import zlib

size=256
pixels=bytearray(size*size)
rng=random.Random(1705)
def point(x,y):
    for dx in range(-5,6):
        for dy in range(-5,6):
            distance=math.hypot(dx,dy)
            if distance>5:continue
            value=round(255*min(1,max(0,(5-distance)/2)))
            index=((int(y)+dy)%size)*size+(int(x)+dx)%size
            pixels[index]=max(pixels[index],value)
def line(a,b):
    steps=max(1,int(max(abs(b[0]-a[0]),abs(b[1]-a[1]))))
    for i in range(steps+1):
        t=i/steps
        point(a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t)
for n in range(5):
    x=rng.uniform(0,size);start=x;old=(x,0)
    for step in range(1,17):
        x=start if step==16 else x+rng.uniform(-19,19)
        new=(x,step*16);line(old,new)
        if step%4==0:
            end=(x+rng.choice((-1,1))*rng.uniform(20,43),step*16-rng.uniform(12,30))
            mid=((new[0]+end[0])*.5+rng.uniform(-7,7),(new[1]+end[1])*.5)
            line(new,mid);line(mid,end)
        old=new
def chunk(name,data):
    return struct.pack('!I',len(data))+name+data+struct.pack('!I',zlib.crc32(name+data)&0xffffffff)
raw=b''.join(b'\0'+pixels[y*size:(y+1)*size] for y in range(size))
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('!2I5B',size,size,8,0,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b'')
dest=Path(__file__).resolve().parents[1]/'SourceArt/Derived/17_nuclear_pumpkin/NuclearCracks.png'
dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(png)
print('PIGSTY_NUCLEAR_CRACK_MASK',dest)
