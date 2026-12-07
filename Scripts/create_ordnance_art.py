"""Original low-poly fruit, vector icons and sample-free audio for high-tier ordnance."""
from pathlib import Path
import array,json,math,random,wave
root=Path(__file__).resolve().parents[1];out=root/'SourceArt/Derived/Ordnance';out.mkdir(parents=True,exist_ok=True)
v=[];faces=[]
for z,r in [(-10,10),(3,18),(15,10)]:
 for i in range(6):
  a=math.tau*i/6;v.append((math.cos(a)*r,math.sin(a)*r,z))
v.extend([(0,0,-14),(0,0,19)])
for i in range(6):
 j=(i+1)%6;faces.append((19,j+1,i+1,'Shell'));faces.append((20,13+i,13+j,'Shell'))
 for row in range(2):
  a=row*6+i+1;b=row*6+j+1;c=(row+1)*6+j+1;d=(row+1)*6+i+1;faces.extend([(a,b,c,'Shell'),(a,c,d,'Shell')])
start=len(v)+1
v.extend([(-2,-2,17),(2,-2,17),(2,2,17),(-2,2,17),(-1,-2,26),(3,-2,26),(3,2,26),(-1,2,26)])
for a,b,c,d in [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]:faces.extend([(start+a,start+b,start+c,'Stem'),(start+a,start+c,start+d,'Stem')])
lines=['mtllib MiniPumpkin.mtl','o MiniPumpkin','s off']+['v %g %g %g'%x for x in v];last=None
for a,b,c,m in faces:
 if m!=last:lines.append('usemtl '+m);last=m
 lines.append(f'f {a} {b} {c}')
(out/'MiniPumpkin.obj').write_text('\n'.join(lines)+'\n');(out/'MiniPumpkin.mtl').write_text('newmtl Shell\nKd 1 .5 .05\nnewmtl Stem\nKd .15 .4 .1\n')
rate=48000;rng=random.Random(41526)
def write(name,data,loop=False):
 peak=max(map(abs,data));data=[x*.82/peak for x in data]
 if not loop:
  for i in range(96):data[i]*=i/96;data[-1-i]*=i/96
 p=root/'SourceArt/Audio'/(name+'.wav');p.parent.mkdir(parents=True,exist_ok=True)
 with wave.open(str(p),'wb') as f:f.setnchannels(1);f.setsampwidth(2);f.setframerate(rate);f.writeframes(array.array('h',(round(x*32767) for x in data)).tobytes())
 return {'name':name,'seconds':len(data)/rate,'peak':max(map(abs,data)),'loop':loop,'source':'Original procedural synthesis; no samples'}
loop=[(.48*math.sin(math.tau*112*i/rate)+.2*math.sin(math.tau*224*i/rate)+.09*math.sin(math.tau*448*i/rate))*(.86+.14*math.sin(math.tau*8*i/rate)) for i in range(rate)]
charge=[math.sin(math.tau*(360+900*(i/rate))*i/rate)*math.exp(-18*i/rate) for i in range(int(.3*rate))]
blast=[];lp=0;phase=0
for i in range(int(3.8*rate)):
 t=i/rate;lp+=.012*(rng.uniform(-1,1)-lp);phase+=math.tau*(30+40*math.exp(-t*7))/rate
 envelope=min(1,t/.006)*math.exp(-t*1.05);blast.append(envelope*(.55*math.sin(phase)+2.3*lp)+.15*rng.uniform(-1,1)*math.exp(-t*14))
receipt={'mini_pumpkin_triangles':len(faces),'models':'Procedural accessory/projectile, no Meshy quota used','audio':[write('beam_loop',loop,True),write('beam_charge',charge),write('solar_blast',blast)]}
(out/'source.json').write_text(json.dumps(receipt,indent=2)+'\n')
svg='<svg xmlns="http://www.w3.org/2000/svg" width="192" height="64" viewBox="0 0 192 64" fill="none" stroke="#315e4a" stroke-width="4" stroke-linecap="round" stroke-linejoin="round"><title>Beam / Cluster / Solar: three square cells</title><path d="M8 49L52 13M15 57L59 21M8 27L11 8L22 14"/><g transform="translate(64)"><path d="M32 9V30L12 51M32 30L53 51"/><circle cx="12" cy="51" r="7"/><circle cx="53" cy="51" r="7"/></g><g transform="translate(128)"><circle cx="32" cy="32" r="12"/><path d="M32 5V13M32 51V59M5 32H13M51 32H59M13 13L19 19M45 45L51 51M13 51L19 45M45 19L51 13"/></g></svg>'
(root/'SourceArt/UI/OrdnanceAbilities.svg').write_text(svg+'\n');print(json.dumps(receipt,indent=2))
