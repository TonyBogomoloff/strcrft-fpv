from pathlib import Path
import json,re
r=Path("/mnt/avalanche_old/starcraft-pov");a=r/"assets";t=r/"tools";out=r/"project/Tools/SC2"
units=[u for u in json.loads((a/"scoped60-manifest.json").read_text()) if u["kind"]=="units"]
sizes={p:int(n) for n,p in (l.split("\t",1) for l in (a/"catalog-sizes.tsv").read_text().splitlines())}
rows=[]
for u in units:
 aliases=[u["name"]]+({"vikingfighter":["viking"],"siegetank":["siegetanksieged"]}.get(u["name"],[]))
 for p,n in sizes.items():
  low=p.lower();stem=low.rsplit("\\",1)[-1]
  if not low.startswith("mods\\liberty.sc2mod\\base.sc2assets\\assets\\"):continue
  if not low.endswith((".m3",".m3a")):continue
  if "blackops" in low or "marinecorpse" in low:continue
  if any(re.match(re.escape(x)+r"_?(death|dead|ragdoll|corpse)",stem) for x in aliases):
   rows.append(dict(name=u["name"],race=u["race"],path=p,bytes=n))
(a/"death-manifest.json").write_text(json.dumps(rows,indent=2))
(a/"death-selection.txt").write_text("\n".join(sorted({x["path"] for x in rows}))+"\n")
print("selected",len(rows),"bytes",sum(x["bytes"] for x in rows))
for u in units:print(u["name"],sum(x["name"]==u["name"] for x in rows))
