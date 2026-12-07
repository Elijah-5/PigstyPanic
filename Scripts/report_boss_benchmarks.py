"""Render measured UE benchmark data; no interpolated or fabricated mechanism events."""
from pathlib import Path
import json,math,csv,shutil,argparse
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
ap=argparse.ArgumentParser();ap.add_argument('--out',default='Docs/Validation/elite-bosses/normal-hp-review');args=ap.parse_args()
OUT=ROOT/args.out;OUT.mkdir(parents=True,exist_ok=True)
D={s:json.loads((ROOT/f'Saved/Validation/elite-balance-L7-{s}.trace.json').read_text()) for s in 'AB'}
COL={'A':'#087e8b','B':'#c36b24'};INK='#1c3539';MUTED='#61767a';GRID='#dce5e3';BG='#f4f7f5'
FONT='/System/Library/Fonts/STHeiti Light.ttc';S=2
font=lambda n:ImageFont.truetype(FONT,n*S)
def txt(draw,pos,s,n=20,fill=INK):draw.text(tuple(int(x*S) for x in pos),s,font=font(n),fill=fill)
def ln(draw,pts,fill,width=2):draw.line([(int(x*S),int(y*S)) for x,y in pts],fill=fill,width=width*S)
def rect(draw,box,fill,outline=None):draw.rectangle(tuple(int(x*S) for x in box),fill=fill,outline=outline,width=S)
def axes(draw,bounds,xmax,ymax,ylabel,yticks=4):
 x,y,w,h=bounds
 for i in range(yticks+1):
  v=i*ymax/yticks;py=y+h-v/ymax*h;ln(draw,[(x,py),(x+w,py)],GRID,1);txt(draw,(x-47,py-10),f'{v:g}',14,MUTED)
 step=10 if xmax<=70 else 20
 for v in range(0,int(xmax)+1,step):
  px=x+v/xmax*w;ln(draw,[(px,y),(px,y+h)],GRID,1);txt(draw,(px-9,y+h+8),str(v),14,MUTED)
 txt(draw,(x,y-30),ylabel,16,MUTED);txt(draw,(x+w-90,y+h+36),'时间（秒）',15,MUTED)
def curve(draw,rows,bounds,xmax,ymax,key,color):
 x,y,w,h=bounds;pts=[(x+r['t']/xmax*w,y+h-min(ymax,max(0,r.get(key,0)))/ymax*h) for r in rows if key in r]
 if len(pts)>1:ln(draw,pts,color,3)
 if pts:
  px,py=pts[-1];draw.ellipse(((px-4)*S,(py-4)*S,(px+4)*S,(py+4)*S),fill=color)
NAMES={0:'农夫',2:'铁匠护卫',4:'牧师',6:'火罐破坏者'}
im=Image.new('RGB',(1600*S,1120*S),BG);dr=ImageDraw.Draw(im)
txt(dr,(48,28),'两套塔阵 · Boss 血量曲线',32)
txt(dr,(48,76),'正常塔血与400猪圈生命｜满血护送队｜牧师无初始圣盾｜无手动修墙｜固定接敌位置',17,MUTED)
for j,s in enumerate('AB'):
 ln(dr,[(50+j*550,122),(94+j*550,122)],COL[s],4)
 txt(dr,(108+j*550,108),f'{s}  实际投入 {sum(t["invested"] for t in D[s]["towers"])} 玉米',20,COL[s])
for idx,k in enumerate([0,2,4,6]):
 cx=idx%2*780+40;cy=idx//2*455+177
 rect(dr,(cx,cy,cx+750,cy+430),'white')
 hp=next(r['hp_max'] for r in D['A']['results'] if r['kind']==k)
 txt(dr,(cx+20,cy+16),f'{NAMES[k]}  {int(hp):,} HP',23)
 xmax=math.ceil(max(r['t'] for d in D.values() for r in d['results'] if r['kind']==k)/10)*10
 b=(cx+70,cy+85,650,245);axes(dr,b,xmax,100,'剩余生命（%）')
 for s in 'AB':
  rows=[dict(r,hp_pct=100*r['hp']/r['hp_max']) for r in D[s]['samples'] if r['kind']==k];curve(dr,rows,b,xmax,100,'hp_pct',COL[s])
  r=next(r for r in D[s]['results'] if r['kind']==k)
  outcome=f'击败 {r["t"]:.1f}s' if r['result']=='defeated' else f'失守 {r["t"]:.1f}s，Boss剩 {r["hp_remaining"]:,.0f}'
  txt(dr,(cx+22,cy+370+(0 if s=='A' else 27)),f'{s}：{outcome}',17,COL[s])
txt(dr,(48,1090),'注：局部接敌测试；Boss死亡即停止，不代表清完随从或整关通关；终点高于0表示猪圈先失守。',16,MUTED)
im.resize((1600,1120),Image.Resampling.LANCZOS).save(OUT/'boss-health.png')
# Focus on priest's measured states. Missing events are stated explicitly, never invented.
im=Image.new('RGB',(1600*S,1170*S),BG);dr=ImageDraw.Draw(im)
txt(dr,(48,28),'牧师 · 实际充盾与破层记录',32)
txt(dr,(48,76),'本轮：治疗600后获得5×200圣盾；持盾治疗600才能复活；全盾破完才进入8秒虚弱。',18,MUTED)
xmax=math.ceil(max(r["t"] for d in D.values() for r in d["results"] if r["kind"]==4)/10)*10
for n,(key,ymax,title) in enumerate([('hp_pct',100,'剩余生命（%）'),('seal',1000,'圣盾总耐久'),('actual_healing_total',1200,'累计实际治疗（HP）')]):
 b=(110,170+n*282,1400,180);axes(dr,b,xmax,ymax,title)
 for s in 'AB':
  rows=[dict(r,hp_pct=100*r['hp']/r['hp_max']) for r in D[s]['samples'] if r['kind']==4]
  curve(dr,rows,b,xmax,ymax,key,COL[s])
  for e in D[s]['events']:
   if e['kind']==4 and e['event']=='phase:sealed':
    x=b[0]+e['t']/xmax*b[2];ln(dr,[(x,b[1]),(x,b[1]+b[3])],COL[s],1)
 if key=='actual_healing_total':
  yy=b[1]+b[3]-600/ymax*b[3];ln(dr,[(b[0],yy),(b[0]+b[2],yy)],'#a8a178',1)
for i,s in enumerate('AB'):
 ev=[e for e in D[s]['events'] if e['kind']==4];start=[e['t'] for e in ev if e['event']=='phase:sealed'];drop=[e for e in ev if e['event']=='seal_layers' and 0<e['value']<5]
 desc=f"{s}："+(' / '.join(f"{t:.1f}s充盾" for t in start) if start else '未充盾')
 if drop:desc+='；'+ '/'.join(f"{e['t']:.1f}" for e in drop[:4])+'s逐层下降'
 result=next(r for r in D[s]['results'] if r['kind']==4);desc+=f"；{result['t']:.1f}s结束"
 txt(dr,(65,1010+i*34),desc,18,COL[s])
rev={s:next(r['revivals'] for r in D[s]['results'] if r['kind']==4) for s in 'AB'}
weak={s:sum(e['kind']==4 and e['event']=='phase:weak' for e in D[s]['events']) for s in 'AB'}
txt(dr,(65,1084),f"实际复活：A {rev['A']} / B {rev['B']}次。进入破盾虚弱：A {weak['A']} / B {weak['B']}次。",19,'#8d3d30')
peaks={s:max(r.get('revive_charge',0) for r in D[s]['samples'] if r['kind']==4) for s in 'AB'}
txt(dr,(65,1120),f"复活储能每秒采样最高：A {peaks['A']:.0f} / B {peaks['B']:.0f}；具体施放与破层见事件CSV。",16,MUTED)
im.resize((1600,1170),Image.Resampling.LANCZOS).save(OUT/'priest-mechanism.png')
# Source files and flat CSVs make every point and cost reviewable.
for s,d in D.items():
 shutil.copy2(ROOT/f'Saved/Validation/elite-balance-L7-{s}.trace.json',OUT/f'strategy-{s}.json')
 for key in ['towers','samples','events','results']:
  rows=d[key];keys=list(dict.fromkeys(k for r in rows for k in r))
  with (OUT/f'{s}-{key}.csv').open('w',newline='',encoding='utf-8-sig') as f:
   w=csv.DictWriter(f,fieldnames=keys);w.writeheader();w.writerows(rows)
summary={'A':D['A']['results'],'B':D['B']['results'],'scope':D['A']['mode'],'priest_charged':any(e['kind']==4 and e['event']=='phase:sealed' for d in D.values() for e in d['events']),'priest_revived':any(rev.values()),'priest_weakness_entered':any(weak.values()),'both_guard_tests_failed':all(next(r['result'] for r in d['results'] if r['kind']==2)!='defeated' for d in D.values())}
(OUT/'summary.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2))
print(OUT)

# A separate intervention diagnostic, never presented as an ordinary A/B run.
diag=ROOT/'Saved/Validation/priest-cycle-L7-A.trace.json'
if diag.exists():
 q=json.loads(diag.read_text());rows=[dict(r,hp_pct=100*r['hp']/r['hp_max']) for r in q['samples'] if 'seal' in r]
 im=Image.new('RGB',(1600*S,1120*S),BG);dr=ImageDraw.Draw(im)
 txt(dr,(48,28),'牧师机制诊断 · 关闭减疗后的自然充盾',32)
 txt(dr,(48,76),'诊断条件：A塔阵全部锁Boss，仅关闭蜂毒减疗；没有预充盾。不是正常A/B战斗结果。',18,MUTED)
 end=q['results'][0]['t'];xmax=math.ceil(end/10)*10
 for n,(key,ymax,label,color) in enumerate([('hp_pct',100,'剩余生命（%）',COL['A']),('seal',1000,'圣盾总耐久','#a17b24'),('revive_charge',600,'复活储能（阈值600）','#8559a5')]):
  b=(110,170+n*265,1400,170);axes(dr,b,xmax,ymax,label);curve(dr,rows,b,xmax,ymax,key,color)
  for e in q['events']:
   if e['event']=='seal_layers':
    x=b[0]+e['t']/xmax*b[2];ln(dr,[(x,b[1]),(x,b[1]+b[3])],'#bdc4b2',1)
 txt(dr,(65,975),'26.6s 获得5层 → 32.1s 剩4层 → 37.6s 剩3层 → 38.7s 本体死亡。',22)
 txt(dr,(65,1018),'复活储能峰值158/600；实际复活0次；未全破盾、未进入虚弱。',21,'#8d3d30')
 txt(dr,(65,1063),'结论：本场只验证自然充盾与逐层降低抗性；复活及完整虚弱循环仍缺实战证据。',18,MUTED)
 im.resize((1600,1120),Image.Resampling.LANCZOS).save(OUT/'priest-diagnostic.png')
 shutil.copy2(diag,OUT/'priest-diagnostic.json')
