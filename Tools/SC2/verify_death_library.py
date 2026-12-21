from pathlib import Path
import json
a=Path("/mnt/avalanche_old/starcraft-pov/assets")
summary=json.loads((a/"death-summary.json").read_text());sizes={p:int(n) for n,p in (l.split("\t",1) for l in (a/"catalog-sizes.tsv").read_text().splitlines())}
paths=set((a/"death-selection.txt").read_text().splitlines()+(a/"death-dependencies.txt").read_text().splitlines())
errors=[]
for p in paths:
 f=a/"library"/p.replace("\\","/")
 if not f.exists() or f.stat().st_size!=sizes[p]:errors.append(p)
c=json.loads((a/"death-coverage.json").read_text())
summary.update(verified_files=len(paths),size_mismatches=errors,total_logical_bytes=sum(sizes[p] for p in paths),covered_units=sum(any(any("death" in s.lower() for s in v.get("sequences",[])) for v in x["variants"]) or bool(x["embedded_death"]) for x in c["units"]),parse_errors=c["parse_errors"],excluded_candidates_note="Two BlackOps models and ten Marine corpse props excluded after review; downloaded candidate files retained.")
(a/"death-summary.json").write_text(json.dumps(summary,indent=2));print(json.dumps(summary))
assert not errors and not c["parse_errors"] and summary["covered_units"]==30
