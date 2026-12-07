"""Read source texture colours to assign material regions, without editing images.
Uses a small standard-library RGB PNG reader so UE's Python needs no packages.
Geometry, original UV coordinates and triangle count remain unchanged.
"""
from pathlib import Path
import struct,zlib,math

def read_rgb_png(path):
 data=Path(path).read_bytes();assert data[:8]==b'\x89PNG\r\n\x1a\n'
 p=8;compressed=[]
 while p<len(data):
  n=struct.unpack('>I',data[p:p+4])[0];kind=data[p+4:p+8];chunk=data[p+8:p+8+n];p+=n+12
  if kind==b'IHDR':w,h,depth,color,_,_,interlace=struct.unpack('>IIBBBBB',chunk);assert depth==8 and color in (2,6) and not interlace
  if kind==b'IDAT':compressed.append(chunk)
  if kind==b'IEND':break
 raw=zlib.decompress(b''.join(compressed));bpp=3 if color==2 else 4;stride=w*bpp;rows=[];old=bytearray(stride);i=0
 for _ in range(h):
  filt=raw[i];i+=1;row=bytearray(raw[i:i+stride]);i+=stride
  for x in range(stride):
   a=row[x-bpp] if x>=bpp else 0;b=old[x];c=old[x-bpp] if x>=bpp else 0
   if filt==1:v=a
   elif filt==2:v=b
   elif filt==3:v=(a+b)//2
   elif filt==4:
    v0=a+b-c;pa=abs(v0-a);pb=abs(v0-b);pc=abs(v0-c);v=a if pa<=pb and pa<=pc else b if pb<=pc else c
   elif filt==0:v=0
   else:raise ValueError('PNG filter '+str(filt))
   row[x]=(row[x]+v)&255
  rows.append(row);old=row
 def sample(uv):
  # UE FBX UV zero is top-left in the original imported texture.
  x=min(w-1,max(0,int(uv[0]*w)));y=min(h-1,max(0,int(uv[1]*h)));j=x*bpp
  return tuple(rows[y][j+k]/255 for k in range(3))
 return sample

CENTRES=((-46.,-45.),(0.,0.),(46.,-45.))
def region(positions,uvs,sample):
 p=[sum(v[j] for v in positions)/len(positions) for j in range(3)]
 slot=min(range(3),key=lambda i:sum((p[j]-CENTRES[i][j])**2 for j in range(2)))
 colors=[sample([sum(v[j] for v in uvs)/len(uvs) for j in range(2)])]
 for i in range(len(uvs)):
  colors.append(sample([(uvs[i][j]*2+sum(v[j] for v in uvs)/len(uvs))/3 for j in range(2)]))
 r,g,b=[sum(c[j] for c in colors)/len(colors) for j in range(3)]
 # The ivory/gold petals form an existing geometric boundary; do not paint
 # arbitrary XY slices through the lid or turn the green plumbing transparent.
 if p[2]>33 and r>g*.94 and r>b*1.05:return 'Lotus'+str(slot)
 radius=45 if slot!=1 else 40
 centre=CENTRES[slot] if slot!=1 else (0,17)
 close=sum((p[j]-centre[j])**2 for j in range(2))<radius*radius
 if -34<p[2]<41 and close and g>.46 and g-r>.13 and g-b>.055:return 'Glass'+str(slot)
 return 'Frame'


def clean_region(positions,uvs,sample):
 """Conservative glass boundary; every tube and lower support stays opaque.
 The joined source has tube surfaces beside/under the jars, so green texels alone
 cannot identify glass. Glass is restricted to the exposed upper vessel shell.
 Opaque parts use solid semantic colours instead of the smeared baked atlas.
 """
 p=[sum(v[j] for v in positions)/len(positions) for j in range(3)]
 slot=min(range(3),key=lambda i:sum((p[j]-CENTRES[i][j])**2 for j in range(2)))
 mid=[sum(v[j] for v in uvs)/len(uvs) for j in range(2)]
 colors=[sample(mid)]+[sample([(uv[j]*2+mid[j])/3 for j in range(2)]) for uv in uvs]
 r,g,b=[sum(c[j] for c in colors)/len(colors) for j in range(3)]
 if p[2]>33 and r>g*.94 and r>b*1.05:return 'Lotus'+str(slot)
 centre=CENTRES[slot] if slot!=1 else (0,17)
 close=sum((p[j]-centre[j])**2 for j in range(2))<(45 if slot!=1 else 40)**2
 # No vertex of a transparent face can reach the piping/retaining-band zone.
 if min(v[2] for v in positions)>=17.5 and p[2]<41 and close and g>.46 and g-r>.13 and g-b>.055:return 'Glass'+str(slot)
 gold=r>.65 and g>.45 and b<.32 and r>b*2 and g>b*1.5
 ivory=r>.72 and g>.62 and b>.38
 if ivory and p[1]>30 and -33<p[2]<25:return 'Mark'
 if gold:return 'Fitting'
 # The lower mounting socket is one calm dark timber colour; the frame is
 # painted as complete bands, not alternating brown/green texture flecks.
 if p[2]<-34:return 'Frame'
 if (-34<p[2]<-16 and (p[1]<15 or abs(p[0])>58)) or (abs(p[0])>73 and p[1]<40 and p[2]<15) or (p[1]<-73 and p[2]<15):return 'Frame'
 return 'Pipe'
