import bpy,json,sys,os
from pathlib import Path
r=Path("/mnt/avalanche_old/starcraft-pov/assets");catalog=json.loads((r/"all-animation-manifest.json").read_text());report=json.loads((r/"converted/gameplay-clips-manifest.json").read_text()) if os.environ.get("SC2_EXPORT_UNITS") else {}
labels=["Walk","Stand","Unburrow","Attack","Attack 01","Attack 02","Fidget","Fidget 01","Death","Stand Victory","Stand Victory 01"]
for unit in ("marine","firebat","zergling","hydralisk","ultralisk","medivac","marinedeath","zerglingdeath","hydraliskdeath"):
 if os.environ.get("SC2_EXPORT_UNITS") and unit not in os.environ["SC2_EXPORT_UNITS"].split(","):continue
 bpy.ops.wm.open_mainfile(filepath=str(r/"converted"/unit/(unit+".blend")))
 rig=next(o for o in bpy.data.objects if o.type=="ARMATURE");defaults=bpy.data.actions["Armature_DEFAULTS"]
 source=next(x for x in catalog if (x["path"].rsplit(chr(92),1)[-1]==unit+".m3" if unit.endswith("death") else x["name"]==unit and x["source_kind"]=="base"))
 ranges={x["name"]:[round(x["start_ms"]*.03),round(x["end_ms"]*.03)] for x in source["sequences"]}
 unitlabels=labels+(["Stand Work Start","Stand Work","Stand Work End","Walk 01","Walk 02"] if unit=="medivac" else [])
 if unit.endswith("death"):unitlabels=["Death","Death 01","Death 02","Death 03","Death 04","Death 05"]
 out=r/"converted/gameplay_clips"/unit;out.mkdir(parents=True,exist_ok=True);report[unit]={}
 for label in unitlabels:
  base=bpy.data.actions.get("Armature_"+label+"_full")
  if not base:continue
  assert label in ranges,(unit,label)
  action=base.copy();action.name="Gameplay_"+label.replace(" ","")
  keys={(f.data_path,f.array_index) for f in action.fcurves}
  subs=[a for a in bpy.data.actions if a!=base and a.name.startswith("Armature_"+label+"_") and a!=defaults]
  for src in subs+[defaults]:
   for f in src.fcurves:
    if not f.data_path.startswith("pose.bones[") or (f.data_path,f.array_index) in keys:continue
    nf=action.fcurves.new(f.data_path,index=f.array_index);keys.add((f.data_path,f.array_index))
    if src==defaults:nf.keyframe_points.insert(0,f.evaluate(0)).interpolation="CONSTANT"
    else:
     for pt in f.keyframe_points:
      np=nf.keyframe_points.insert(pt.co.x,pt.co.y);np.interpolation=pt.interpolation;np.handle_left_type=pt.handle_left_type;np.handle_right_type=pt.handle_right_type;np.handle_left=pt.handle_left;np.handle_right=pt.handle_right
  start,end=ranges[label];assert start>=0 and end>start
  rig.animation_data.action=action;scene=bpy.context.scene;scene.frame_start=start;scene.frame_end=end;scene.frame_set(start)
  path=out/(label.replace(" ","")+".fbx")
  bpy.ops.export_scene.fbx(filepath=str(path),object_types={"ARMATURE"},add_leaf_bones=False,armature_nodetype="NULL",bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,axis_forward="-Y",axis_up="Z")
  report[unit][label.replace(" ","")]={"fbx":str(path),"sequence":label,"source_model":source["path"],"frames":[start,end],"duration":(end-start)/30.,"composition":[base.name]+[a.name for a in subs]+[defaults.name]}
  bpy.data.actions.remove(action)
 (r/"converted/gameplay-clips-manifest.json").write_text(json.dumps(report,indent=2));print("UNIT_CLIPS",unit,len(report[unit]),flush=True)

