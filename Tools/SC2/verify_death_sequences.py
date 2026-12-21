from pathlib import Path
import importlib.util,json
r=Path("/mnt/avalanche_old/starcraft-pov");a=r/"assets"
spec=importlib.util.spec_from_file_location("sc2_m3",r/"tools/m3studio/io_m3.py");m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
base=[u for u in json.loads((a/"scoped60-manifest.json").read_text()) if u["kind"]=="units"];deaths=json.loads((a/"death-manifest.json").read_text())
def seqs(row):
 try:
  f=a/"library"/row["path"].replace("\\","/");d=m.M3SectionList.load(str(f));model=d[d[0][0].model][0]
  return {"path":row["path"],"bytes":f.stat().st_size,"sequences":[d[x.name].content_to_string() for x in d[model.sequences]]}
 except Exception as e:return {"path":row["path"],"error":str(e)}
coverage=[]
for u in base:
 b=seqs(u);variants=[seqs(x) for x in deaths if x["name"]==u["name"]]
 coverage.append({"unit":u["name"],"race":u["race"],"base":b,"embedded_death":[x for x in b.get("sequences",[]) if "death" in x.lower()],"variants":variants})
report={"units":coverage,"parse_errors":[x for c in coverage for x in [c["base"]]+c["variants"] if "error" in x]}
(a/"death-coverage.json").write_text(json.dumps(report,indent=2))
for c in coverage:print(c["unit"],"embedded",c["embedded_death"],"external",len(c["variants"]))
print("ERRORS",len(report["parse_errors"]))
