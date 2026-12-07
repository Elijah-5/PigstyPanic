"""Plot measured normal A/B priest encounters and export their lifecycle evidence."""
import csv
import json
import math
import shutil
import argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--packaged',action='store_true')
args=parser.parse_args()
prefix='packaged-' if args.packaged else ''
def source(s):
    return ROOT / f'Saved/Validation/{prefix}priest-balance-L7-{s}.trace.json'
OUT = ROOT / 'Docs/Validation/priest-cycle/final'
OUT.mkdir(parents=True, exist_ok=True)
DATA = {s: json.loads(source(s).read_text()) for s in 'AB'}
COLOR = {'A': '#087e8b', 'B': '#c36b24'}
INK, MUTED, GRID = '#1c3539', '#61767a', '#dce5e3'
SCALE = 2
FONT = '/System/Library/Fonts/STHeiti Light.ttc'
im = Image.new('RGB', (1600*SCALE, 1450*SCALE), '#f4f7f5')
dr = ImageDraw.Draw(im)

def text(x, y, value, size=18, color=INK):
    dr.text((int(x*SCALE), int(y*SCALE)), value, fill=color,
            font=ImageFont.truetype(FONT, size*SCALE))

def line(points, color, width=2):
    dr.line([(int(x*SCALE), int(y*SCALE)) for x, y in points], fill=color, width=width*SCALE)

def first(d, name):
    return next((e['t'] for e in d['events'] if e['event'] == name), None)

def time_label(t):
    return '未触发' if t is None else f'{t:.1f}s'

summary = {}
for s, d in DATA.items():
    assert not d['diagnostic_no_antiheal'], 'Do not plot a diagnostic as normal combat'
    old = json.loads((ROOT/f'Docs/Validation/elite-bosses/split-target-review/strategy-{s}.json').read_text())
    assert d['towers'] == old['towers'], f'{s} tower stats, layout, investments or targeting changed'
    result = d['results'][0]
    charge = first(d, 'phase:sealed')
    revive = first(d, 'revive_completed')
    weak = first(d, 'phase:weak')
    recovered = next((e['t'] for e in d['events'] if weak is not None and e['t'] > weak and e['event'] in ('phase:healing_charge', 'phase:sealed')), None)
    recharged = next((e['t'] for e in d['events'] if recovered is not None and e['t'] >= recovered and e['event'] == 'phase:sealed'), None)
    summary[s] = dict(result=result, first_seal=charge, first_revival=revive, first_weakness=weak,
                      first_recovery=recovered, next_seal=recharged,
                      seal_cycles=sum(e['event']=='phase:sealed' for e in d['events']),
                      revivals=result['revivals'], weakness_cycles=sum(e['event']=='phase:weak' for e in d['events']),
                      normal_towers_match_previous=True, source='packaged Mac app' if args.packaged else 'editor runtime',
                      seal_healing=d['priest_seal_healing'], revival_healing=d['priest_revival_healing'])
    shutil.copy2(source(s), OUT/f'{s}-trace.json')
    for key in ('towers', 'samples', 'events', 'results'):
        rows=d[key]
        with (OUT/f'{s}-{key}.csv').open('w', newline='', encoding='utf-8-sig') as f:
            fields=list(dict.fromkeys(k for r in rows for k in r))
            w=csv.DictWriter(f, fieldnames=fields);w.writeheader();w.writerows(rows)

text(48, 28, '牧师 Boss · 正常塔阵完整机制实测', 32)
health=int(DATA['A']['results'][0]['hp_max'])
seal=DATA['A']['priest_seal_healing'];revival=DATA['A']['priest_revival_healing']
text(48, 77, f'生命 {health:,}｜实际治疗 {seal:g} 充盾 / {revival:g} 复活｜减疗正常生效｜无初始盾、无手动修墙', 18, MUTED)
for i, s in enumerate('AB'):
    line([(50+i*670, 124), (94+i*670, 124)], COLOR[s], 4)
    text(108+i*670, 110, f'{s}  原塔阵 / 索敌 / 造价均保持：{sum(t["invested"] for t in DATA[s]["towers"])} 玉米', 19, COLOR[s])
xmax=math.ceil(max(d['results'][0]['t'] for d in DATA.values())/20)*20
for panel, (key, ymax, label) in enumerate([('hp', health, '剩余生命（HP）'), ('seal', 1000, '圣盾总耐久'), ('revive_charge', revival, '复活储能')]):
    x,y,w,h=110,205+panel*265,1400,170
    text(x,y-34,label,19,MUTED)
    for i in range(5):
        value=ymax*i/4;py=y+h-h*i/4
        line([(x,py),(x+w,py)],GRID,1);text(45,py-10,f'{value:g}',14,MUTED)
    for value in range(0,xmax+1,20):
        px=x+value/xmax*w;line([(px,y),(px,y+h)],GRID,1);text(px-9,y+h+9,str(value),14,MUTED)
    text(x+w-130,y+h+35,'游戏时间（秒）',15,MUTED)
    for s,d in DATA.items():
        pts=[(x+r['t']/xmax*w,y+h-min(ymax,max(0,r[key]))/ymax*h) for r in d['samples'] if key in r]
        if len(pts)>1:line(pts,COLOR[s],3)
        if key=='hp':
            for e in d['events']:
                if e['event'] in ('phase:sealed','revive_completed','phase:weak') and 'hp' in e:
                    px=x+e['t']/xmax*w;py=y+h-e['hp']/ymax*h
                    dr.ellipse(((px-3)*SCALE,(py-3)*SCALE,(px+3)*SCALE,(py+3)*SCALE),fill=COLOR[s])

text(52, 1015, '关键时间点（实际事件逐帧记录）', 24)
for i, (label,key) in enumerate([('首次自然充盾','first_seal'),('首次完成复活','first_revival'),('五层全破 / 虚弱开始','first_weakness'),('8秒虚弱结束','first_recovery'),('恢复后再次充盾','next_seal')]):
    y=1060+i*39;text(65,y,label,20)
    for j,s in enumerate('AB'):text(620+j*440,y,f'{s}  {time_label(summary[s][key])}',21,COLOR[s])
for i,s in enumerate('AB'):
    r=summary[s];result=r['result'];outcome='击败' if result['result']=='defeated' else result['result']
    text(65,1278+i*36,f'{s}：{outcome} {result["t"]:.1f}s，猪圈 {result["sty_hp"]:.0f} HP；充盾 {r["seal_cycles"]} 次 / 复活 {r["revivals"]} 次 / 虚弱 {r["weakness_cycles"]} 次。',20,COLOR[s])
text(65,1370,'局部接敌测试，3800预算独立重置；每秒采样曲线，事件时间精确到游戏帧。',17,MUTED)
text(65,1402,'Boss本体死亡即停止，不代表清完随从或整关通关。圆点：充盾 / 完成复活 / 全破盾。',17,MUTED)
im.resize((1600,1450),Image.Resampling.LANCZOS).save(OUT/'priest-normal-cycle.png')
(OUT/'summary.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2))
print(json.dumps(summary,ensure_ascii=False,indent=2))
