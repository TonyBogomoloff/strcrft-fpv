from pathlib import Path
import argparse,json,re,runpy,importlib.util
R=Path("/mnt/avalanche_old/starcraft-pov"); A=R/"assets"; HERE=Path(__file__).parent
parser=argparse.ArgumentParser();parser.add_argument("--scope",choices=["death","all"],default="all");parser.add_argument("phase",choices=["select","deps","verify"]);args=parser.parse_args()
if args.scope=="death":
 runpy.run_path(str(HERE/{"select":"select_deaths.py","deps":"death_dependencies.py","verify":"verify_death_sequences.py"}[args.phase]))
 if args.phase=="verify":runpy.run_path(str(HERE/"verify_death_library.py"))
 raise SystemExit()
prefix="all-animation";sizes={p:int(n) for n,p in (l.split("\t",1) for l in (A/"catalog-sizes.tsv").read_text().splitlines())}
base=[x for x in json.loads((A/"scoped60-manifest.json").read_text()) if x["kind"]=="units"]
extras={"vikingfighter":["vikingassault","vikingmorph"],"hellion":["hellionex1","hellionex1tank","hellionex1morph"],"siegetank":["siegetankmorph","siegetankrebuild","tank"],"thor":["thorex1","thorbirth","thorbuild","thortransit","thorwrecked"],"ghost":["ghostex1","ghostex3","ghost_alternate"],"reaper":["reapernojet"],"medivac":["medivacex1"],"zergling":["zerglingex1","zerglingex1a","zerglingex1b","zerglingrespawnegg"],"baneling":["banelingex1","banelingex1a","banelingex1b","banelingegg"],"roach":["roachex1","roachex1a","roachex1b"],"ravager":["ravager_egg"],"hydralisk":["hydraliskex1a","hydraliskex1b"],"lurker":["lurker_ex2","lurkerex1a","lurkerex1b","lurkeregg"],"mutalisk":["mutaliskex1a","mutaliskex1b"],"ultralisk":["ultraliskex1","ultraliskex1a","ultraliskex1b","ultraliskex1egg"],"queen":["queen_ex3"],"zealot":["zealot_ex2","zealotwarpin"],"stalker":["stalkerwarpin"],"sentry":["sentrywarpin"],"hightemplar":["hightemplarwarpin"],"darktemplar":["darktemplar_01","darktemplarwarpin_00","darktemplarwarpin_01"],"immortal":["immortal_ex2","immortalwarpin"],"colossus":["colossusex1"],"archon":["archon_low"],"phoenix":["phoenix_ex2","phoenixwarpin","phoenixwarpinstargate"]}
if args.phase=="select":
 rows={x["path"]:dict(x,source_kind="base") for x in base}
 rows.update({x["path"]:dict(x,source_kind="death") for x in json.loads((A/"death-manifest.json").read_text())})
 for u in base:
  aliases=[u["name"]]+extras.get(u["name"],[])
  if u["name"]=="vikingfighter":aliases+=["viking_morph"]
  if u["name"]=="darktemplar":aliases+=["darktemplar_00","darktemplar_01"]
  if u["name"]=="siegetank":aliases+=["siegetankex2"]
  if u["name"]=="hellion":aliases+=["hellionhellbat_morph"]
  for p,n in sizes.items():
   low=p.lower();f=low.rsplit("\\",1)[-1]
   if not low.startswith("mods\\liberty.sc2mod\\base.sc2assets\\assets\\units\\"):continue
   alternate=f in [x+".m3" for x in extras.get(u["name"],[])]
   anim=any(re.fullmatch(re.escape(x)+r"_?(swarmanims|voidanims|optionalanims|requiredanims|servoanims)\.m3a",f) for x in aliases)
   if alternate or anim:rows[p]=dict(name=u["name"],race=u["race"],path=p,bytes=n,source_kind="external_animation" if anim else "alternate_form")
 (A/(prefix+"-manifest.json")).write_text(json.dumps(list(rows.values()),indent=2))
 (A/(prefix+"-selection.txt")).write_text("\n".join(sorted(rows))+"\n")
 print("SELECTED",len(rows))
elif args.phase=="deps":
 code=(HERE/"death_dependencies.py").read_text().replace("death-manifest","all-animation-manifest").replace("death-dependencies","all-animation-dependencies").replace("death-summary","all-animation-summary")
 exec(compile(code,"all_animation_dependencies","exec"))
else:
 spec=importlib.util.spec_from_file_location("sc2_m3",R/"tools/m3studio/io_m3.py");m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
 rows=json.loads((A/(prefix+"-manifest.json")).read_text());errors=[];count=0
 for row in rows:
  try:
   f=A/"library"/row["path"].replace("\\","/");d=m.M3SectionList.load(str(f));model=d[d[0][0].model][0]
   row["sequences"]=[dict(name=d[x.name].content_to_string(),start_ms=x.anim_ms_start,end_ms=x.anim_ms_end,start_frame_30fps=x.anim_ms_start*.03,end_frame_30fps=x.anim_ms_end*.03) for x in d[model.sequences]]
   count+=len(row["sequences"])
  except Exception as e:errors.append(dict(path=row["path"],error=str(e)))
 files=set((A/(prefix+"-selection.txt")).read_text().splitlines()+(A/(prefix+"-dependencies.txt")).read_text().splitlines())
 mismatches=[p for p in files if not (A/"library"/p.replace("\\","/")).exists() or (A/"library"/p.replace("\\","/")).stat().st_size!=sizes[p]]
 cov=[]
 for u in base:
  seq=[s["name"] for row in rows if row["name"]==u["name"] for s in row.get("sequences",[])]
  cov.append(dict(unit=u["name"],sequences=len(seq),attack=any("attack" in s.lower() for s in seq),death=any("death" in s.lower() for s in seq)))
 summary=json.loads((A/(prefix+"-summary.json")).read_text());summary.update(no_attack_named_units={"medivac":"nonattacking transport/healer","baneling":"suicide explosion uses Death; no Attack-named sequence","hightemplar":"Spell A/Spell/Spell B in base; no Attack-named sequence"},sequence_count=count,coverage=cov,parse_errors=errors,size_mismatches=mismatches,verified_files=len(files),total_logical_bytes=sum(sizes[p] for p in files),scope="30 base units, their death variants, explicitly selected base expansion/morph forms and associated M3A. Excludes heroes, cosmetic skins and animation compatibility/UE retarget validation.")
 (A/(prefix+"-manifest.json")).write_text(json.dumps(rows,indent=2));(A/(prefix+"-summary.json")).write_text(json.dumps(summary,indent=2))
 print("VERIFY",count,"sequences",len(errors),"parse_errors",len(mismatches),"size_mismatches",len(files),"files");print("COVERAGE",cov)
 assert not errors and not mismatches and not summary["models_missing"]
 assert all(x["model"]=="reaper" and x["reference"]=="assets\\textures\\reaper_normal.dds" for x in summary["unresolved_references"]), "Unexpected unresolved dependency"
 assert all(x["death"] and (x["attack"] or x["unit"] in ("medivac","baneling","hightemplar")) for x in cov)
