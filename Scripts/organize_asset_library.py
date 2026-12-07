#!/usr/bin/env python3
"""Centralize editable media and previews, preserving UE import paths and document links."""
from pathlib import Path
import hashlib,json,os,shutil,html
from urllib.parse import quote
ROOT=Path(__file__).resolve().parents[1];LIB=ROOT/'SourceArt';DOC=ROOT/'Docs/Validation';OUT=ROOT/'Docs/Workspace';OUT.mkdir(exist_ok=True)
MEDIA={'.png','.jpg','.jpeg','.webp','.gif','.svg'}
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def alias(path,target):
 assert path.is_relative_to(ROOT) and target.is_relative_to(ROOT)
 path.symlink_to(os.path.relpath(target,path.parent))
relocations=[];removed=[];canonical={}
# Source art is canonical. Existing model/import paths remain stable.
for p in LIB.rglob('*'):
 if p.is_file() and not p.is_symlink() and p.suffix.lower() in MEDIA:canonical.setdefault((p.stat().st_size,sha(p)),p)
for p in sorted(DOC.rglob('*')):
 if not p.is_file() or p.is_symlink() or p.suffix.lower() not in MEDIA:continue
 key=(p.stat().st_size,sha(p));target=canonical.get(key)
 if target is None:
  target=LIB/'Previews/Validation'/p.relative_to(DOC);target.parent.mkdir(parents=True,exist_ok=True);assert not target.exists();shutil.move(str(p),str(target));canonical[key]=target
 else:p.unlink()
 alias(p,target);relocations.append({'document':str(p.relative_to(ROOT)),'canonical':str(target.relative_to(ROOT)),'sha256':key[1]})
# Generated screenshots are not symlinked back: a future smoke run must not overwrite
# a published validation capture. Unique ones are retained in the preview library.
saved=ROOT/'Saved/Validation'
for p in list(saved.rglob('*')):
 if not p.is_file() or p.is_symlink():continue
 if p.suffix.lower() in MEDIA:
  key=(p.stat().st_size,sha(p));target=canonical.get(key)
  if target is None:
   target=LIB/'Previews/Development'/p.relative_to(saved);target.parent.mkdir(parents=True,exist_ok=True);shutil.move(str(p),str(target));canonical[key]=target;relocations.append({'generated_capture':str(p.relative_to(ROOT)),'canonical':str(target.relative_to(ROOT)),'sha256':key[1]})
  else:removed.append({'path':str(p.relative_to(ROOT)),'bytes':p.stat().st_size,'duplicate_of':str(target.relative_to(ROOT))});p.unlink()
# The two published views use exactly the same immutable native dataset.
a=DOC/'statistics/final/native';b=DOC/'statistics/final/audit/native'
if a.is_dir() and b.is_dir() and not b.is_symlink():
 am={str(f.relative_to(a)):f for f in a.rglob('*') if f.is_file()};bm={str(f.relative_to(b)):f for f in b.rglob('*') if f.is_file()}
 if am.keys()==bm.keys() and all(sha(am[k])==sha(bm[k]) for k in am):
  n=sum(f.stat().st_size for f in bm.values());shutil.rmtree(b);alias(b,a);removed.append({'path':str(b.relative_to(ROOT)),'bytes':n,'duplicate_of':str(a.relative_to(ROOT))})
# Drop only exact published duplicates from the scratch audit cache. Small pipeline
# manifests and unique numeric results remain available to authoring/analysis tools.
datasets={}
for p in DOC.rglob('*'):
 if p.is_file() and not p.is_symlink() and p.suffix in {'.json','.csv','.ndjson'} and p.stat().st_size>=1024*1024:datasets.setdefault((p.stat().st_size,sha(p)),p)
for p in saved.rglob('*'):
 if not p.is_file() or p.is_symlink():continue
 if p.suffix=='.log':removed.append({'path':str(p.relative_to(ROOT)),'bytes':p.stat().st_size,'reason':'generated console log'});p.unlink();continue
 if p.suffix in {'.json','.csv','.ndjson'} and p.stat().st_size>=1024*1024:
  key=(p.stat().st_size,sha(p));target=datasets.get(key)
  if target:removed.append({'path':str(p.relative_to(ROOT)),'bytes':key[0],'duplicate_of':str(target.relative_to(ROOT))});p.unlink()
for p in sorted(saved.rglob('*'),key=lambda p:len(p.parts),reverse=True):
 if p.is_dir() and not any(p.iterdir()):p.rmdir()
# An aspect-preserving, offline catalog of the actual source files.
groups=[('Incoming','原始模型与贴图'),('Derived','低模、拆件和可编辑 Blender 工程'),('Handcrafted','手工低模配件'),('AnimationSource','用户提供的动作原件'),('Meshy','角色与建筑立绘、提示词'),('Concepts','升级效果图'),('Accessories','独立配件参考图'),('UI','界面与状态图标'),('FX','特效纹理与提示词'),('Audio','音效'),('Reference','建模参考'),('Data','素材配套数据'),('Previews','实机与制作预览')]
items=[];sections=[]
for folder,title in groups:
 base=LIB/folder
 if not base.exists():continue
 fs=sorted(p for p in base.rglob('*') if p.is_file() and not p.is_symlink());rows=[]
 for p in fs:
  rel=str(p.relative_to(LIB));items.append({'path':rel,'category':folder,'bytes':p.stat().st_size,'type':p.suffix.lower()})
  rows.append('<li><a href="'+quote(rel)+'">'+html.escape(str(p.relative_to(base)))+'</a></li>')
 thumbs=[p for p in fs if p.suffix.lower() in {'.png','.jpg','.jpeg','.svg'}][:12]
 gallery=''.join('<a href="'+quote(str(p.relative_to(LIB)))+'"><img loading="lazy" src="'+quote(str(p.relative_to(LIB)))+'" alt="'+html.escape(p.stem)+'"></a>' for p in thumbs)
 sections.append('<section><h2>'+title+' <small>'+str(len(fs))+' 文件</small></h2><div class="gallery">'+gallery+'</div><details><summary>展开文件列表</summary><ul>'+''.join(rows)+'</ul></details></section>')
page='''<!doctype html><html lang="zh-CN"><meta charset="utf-8"><title>Pigsty Panic 素材库</title><style>body{margin:0;background:#f6f2e5;color:#263e33;font:16px -apple-system,BlinkMacSystemFont,sans-serif}main{max-width:1200px;margin:auto;padding:32px}h1{font-size:30px}h2{font-size:23px}small{font-size:14px;color:#6a776d}.gallery{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:12px}.gallery a{height:150px;background:#e9e5d7;border-radius:10px;padding:6px}.gallery img{width:100%;height:100%;object-fit:contain}section{background:#fffdf6;border-radius:18px;padding:22px;margin:22px 0}details{margin-top:20px}li{margin:7px 0;overflow-wrap:anywhere}a{color:#1d7053}p{line-height:1.65}</style><main><h1>Pigsty Panic 素材库</h1><p>原始模型、可编辑低模工程、动画、图片、UI、特效、声音和提示词统一在此。已有导入路径保持稳定，UE 运行资源仍由 Content 管理。图片按原始比例显示。</p>'''+''.join(sections)+'</main></html>'
(LIB/'index.html').write_text(page);(LIB/'catalog.json').write_text(json.dumps({'version':1,'files':items,'runtime_imports':'Content/Pigsty','image_aspect_ratio':'preserved'},ensure_ascii=False,indent=2)+'\n')
(LIB/'README.md').write_text('# 素材库\n\n打开 [素材总览](index.html) 可查看分类预览及文件列表。\n\n'+''.join('- **'+title+'**：`'+folder+'/`\n' for folder,title in groups)+'\n现有模型导入和生成脚本仍使用原路径。`Content/Pigsty` 是 UE 导入后的运行资源；此处保留可编辑原件。文档中的截图使用相对链接指向 `Previews`，未改图片比例。\n')
report={'relocations':relocations,'duplicates_removed':removed,'duplicate_bytes_removed':sum(x['bytes'] for x in removed),'catalog_files':len(items),'document_links_preserved':True,'runtime_content_moved':False}
(OUT/'asset-organization.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n');print(json.dumps({k:v for k,v in report.items() if k not in ['relocations','duplicates_removed']},ensure_ascii=False,indent=2))
