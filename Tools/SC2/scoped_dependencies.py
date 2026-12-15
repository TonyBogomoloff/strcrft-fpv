from pathlib import Path
import json,re,os
r=Path('/mnt/avalanche_old/starcraft-pov/assets');objects=json.loads((r/'scoped60-manifest.json').read_text());paths=(r/'all-files.txt').read_text().splitlines();by_suffix={};selected=set();missing=[];model_missing=[]
for p in paths:
 if p.lower().endswith(('.dds','.m3a')):
  low=p.lower();idx=low.find('\\assets\\');key=low[idx+1:] if idx>=0 else low
  by_suffix.setdefault(key,[]).append(p)
for obj in objects:
 p=r/'library'/obj['path'].replace('\\','/')
 if not p.exists():model_missing.append(obj['path']);continue
 refs={s.decode().replace('/','\\').lower() for s in re.findall(rb'[ -~]{5,}',p.read_bytes()) if s.lower().endswith((b'.dds',b'.m3a'))}
 for ref in refs:
  matches=by_suffix.get(ref,[])
  matches.sort(key=lambda q:('liberty.sc2mod\\base.sc2assets' not in q,'core.sc2mod\\base.sc2assets' not in q,len(q)))
  if matches:selected.add(matches[0])
  else:missing.append({'model':obj['name'],'reference':ref})
 directory=obj['path'].rsplit('\\',1)[0]+'\\'
 selected.update(q for q in paths if q.startswith(directory) and q.endswith('.m3a'))
for p in selected:
 src=r/'raw'/p.replace('\\','/');dest=r/'library'/p.replace('\\','/')
 if src.exists() and not dest.exists():dest.parent.mkdir(parents=True,exist_ok=True);os.link(src,dest)
(r/'scoped60-dependencies.txt').write_text('\n'.join(sorted(selected))+'\n')
sizes={p:int(n) for n,p in (l.split('\t',1) for l in (r/'catalog-sizes.tsv').read_text().splitlines())}
report={'models':len(objects),'models_missing':model_missing,'dependencies':len(selected),'dependency_bytes':sum(sizes[p] for p in selected),'primary_bytes':sum(o['bytes'] for o in objects),'unresolved_references':missing,'m3a_count':sum(p.endswith('.m3a') for p in selected)}
(r/'scoped60-summary.json').write_text(json.dumps(report,indent=2));print(json.dumps({k:v for k,v in report.items() if k != 'unresolved_references'}));print('UNRESOLVED',len(missing))
if model_missing:raise SystemExit(2)
