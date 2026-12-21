"""Import standalone death models and aliases only; never retarget or reimport base meshes."""
import unreal,json,re,runpy,os
from pathlib import Path
R=Path("/mnt/avalanche_old/starcraft-pov");A=R/"assets";L=unreal.EditorAssetLibrary;T=unreal.AssetToolsHelpers.get_asset_tools()
helper=runpy.run_path(str(R/"project/Scripts/import_sc2.py"))
manifest=json.loads((A/"converted/gameplay-death-textures.json").read_text())
stage=os.environ.get("SC2_ANIMATION_STAGE","all")
receipt=json.loads((A/"gameplay-animations-receipt.json").read_text()) if stage in ("clips","verify","deaths","medivacmesh") else {"units":{},"errors":[]}
receipt["errors"]=[]
def save(o):
 if not L.save_loaded_asset(o):raise RuntimeError("Save failed "+o.get_path_name())
def alias(folder,label,objects):
 suffix="_armature_"+re.sub("[^a-z0-9_]","_",label.lower())+"_full"
 hits=[x for x in objects if isinstance(x,unreal.AnimSequence) and x.get_name().lower().endswith(suffix)]
 if not hits:return None
 assert len(hits)==1,(label,[x.get_name() for x in hits])
 src=hits[0];name=label.replace(" ","");target=folder+"/"+name
 old=unreal.load_asset(target) if L.does_asset_exist(target) else None
 if old and old.get_path_name()!=src.get_path_name():L.delete_asset(target)
 obj=src if src.get_path_name()==target+"."+name else L.duplicate_asset(src.get_path_name(),target)
 save(obj)
 return {"path":obj.get_path_name(),"source":src.get_path_name(),"duration":obj.get_play_length(),"skeleton":obj.get_editor_property("skeleton").get_path_name()}
unreal.SystemLibrary.execute_console_command(None,"Interchange.FeatureFlags.Import.FBX 0")
try:
 for unit in (() if stage in ("clips","verify","deaths","medivacmesh") else ("Marine","Firebat","Zergling","Hydralisk","Ultralisk","Medivac")):
  folder="/Game/Imported/SC2/"+unit
  objects=[unreal.load_asset(p) for p in L.list_assets(folder,recursive=False,include_folder=False) if "_armature_" in p.lower()]
  labels=["Walk","Stand","Unburrow","Attack","Attack 01","Attack 02","Fidget","Fidget 01","Death","Stand Victory","Stand Victory 01"]
  if unit=="Medivac":labels+=["Stand Work Start","Stand Work","Stand Work End","Walk 01","Walk 02"]
  entries={label.replace(" ",""):a for label in labels if (a:=alias(folder,label,objects))}
  receipt["units"][unit]={"aliases":entries,"mesh":folder+"/"+unit+"."+unit}
 for unit in (() if stage in ("clips","verify","medivacmesh") else ("Marine","Zergling","Hydralisk")):
  name=unit+"Death";key=name.lower();folder="/Game/Imported/SC2/"+name
  options=unreal.FbxImportUI()
  for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH,import_as_skeletal=True,import_mesh=True,import_animations=True,import_materials=False,import_textures=False,create_physics_asset=False).items():options.set_editor_property(k,v)
  for data_name in ("skeletal_mesh_import_data","anim_sequence_import_data"):
   data=options.get_editor_property(data_name)
   for k,v in dict(convert_scene=True,convert_scene_unit=True,force_front_x_axis=False,import_uniform_scale=1.).items():data.set_editor_property(k,v)
  task=unreal.AssetImportTask()
  for k,v in dict(filename=str(A/"converted"/key/(key+".fbx")),destination_path=folder,destination_name=name,automated=True,replace_existing=True,replace_existing_settings=True,save=True,options=options,factory=unreal.FbxFactory()).items():task.set_editor_property(k,v)
  T.import_asset_tasks([task])
  objects=[unreal.load_asset(p) for p in L.list_assets(folder,recursive=False,include_folder=False) if "_armature_" in p.lower()]
  mesh=unreal.load_asset(folder+"/"+name);assert isinstance(mesh,unreal.SkeletalMesh)
  entry={"mesh":mesh.get_path_name(),"skeleton":mesh.get_editor_property("skeleton").get_path_name(),"aliases":{},"materials":[]}
  save(mesh.get_editor_property("skeleton"))
  slots=list(mesh.get_editor_property("materials"))
  for slot in slots:
   sn=str(slot.get_editor_property("imported_material_slot_name"));maps=manifest[key]["materials"].get(sn)
   assert maps,(key,sn,list(manifest[key]["materials"]))
   material=unreal.load_asset(folder+"/Materials/M_"+sn) if L.does_asset_exist(folder+"/Materials/M_"+sn) else helper["create_body_material"](key,sn,maps,folder,entry)
   slot.set_editor_property("material_interface",material)
  mesh.set_editor_property("materials",slots);save(mesh)
  for obj in objects:
   if isinstance(obj,(unreal.AnimSequence,unreal.Skeleton)):save(obj)
  assert entry["aliases"]["Death"]["skeleton"]==entry["skeleton"]
  receipt["units"][name]=entry
 if stage not in ("verify","medivacmesh"):
  clips=json.loads((A/"converted/gameplay-clips-manifest.json").read_text())
  for key,mapping in clips.items():
   if stage=="deaths" and not key.endswith("death"):continue
   selected=os.environ.get("SC2_CLIP_UNITS","").split(",")
   if selected!=[""] and key not in selected:continue
   unit={"marinedeath":"MarineDeath","zerglingdeath":"ZerglingDeath","hydraliskdeath":"HydraliskDeath"}.get(key,key.capitalize());folder="/Game/Imported/SC2/"+unit
   mesh=unreal.load_asset(folder+"/"+unit);skeleton=mesh.get_editor_property("skeleton");assert skeleton
   opt=unreal.FbxImportUI()
   for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION,import_mesh=False,import_animations=True,skeleton=skeleton,import_materials=False,import_textures=False).items():opt.set_editor_property(k,v)
   data=opt.get_editor_property("anim_sequence_import_data")
   for k,v in dict(convert_scene=True,convert_scene_unit=True,force_front_x_axis=False,import_uniform_scale=1.).items():data.set_editor_property(k,v)
   for label,info in mapping.items():
    task=unreal.AssetImportTask()
    for k,v in dict(filename=info["fbx"],destination_path=folder+"/GameplaySources",destination_name=label+"Source",automated=True,replace_existing=True,save=True,options=opt,factory=unreal.FbxFactory()).items():task.set_editor_property(k,v)
    T.import_asset_tasks([task])
    found=[o for o in task.get_objects() if isinstance(o,unreal.AnimSequence)]
    assert len(found)==1,(unit,label)
    src=found[0];assert src.get_editor_property("skeleton")==skeleton
    assert abs(src.get_play_length()-info["duration"])<.04,(unit,label,src.get_play_length(),info["duration"])
    target=folder+"/"+label
    if L.does_asset_exist(target):L.delete_asset(target)
    obj=L.duplicate_asset(src.get_path_name(),target);save(obj);save(src)
    receipt["units"][unit]["aliases"][label]={"path":obj.get_path_name(),"source":src.get_path_name(),"duration":obj.get_play_length(),"skeleton":skeleton.get_path_name(),"source_sequence":info["sequence"],"source_duration":info["duration"],"composition":info["composition"]}
 if stage in ("medivacmesh","all"):
  folder="/Game/Imported/SC2/Medivac";mesh=unreal.load_asset(folder+"/Medivac");skeleton=mesh.get_editor_property("skeleton");skelpath=skeleton.get_path_name()
  opt=unreal.FbxImportUI()
  for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH,import_as_skeletal=True,import_mesh=True,import_animations=False,skeleton=skeleton,import_materials=False,import_textures=False,create_physics_asset=False).items():opt.set_editor_property(k,v)
  data=opt.get_editor_property("skeletal_mesh_import_data")
  for k,v in dict(convert_scene=True,convert_scene_unit=True,force_front_x_axis=False,import_uniform_scale=1.).items():data.set_editor_property(k,v)
  task=unreal.AssetImportTask()
  for k,v in dict(filename=str(A/"converted/medivac/medivac_clean.fbx"),destination_path=folder,destination_name="Medivac",automated=True,replace_existing=True,save=True,options=opt,factory=unreal.FbxFactory()).items():task.set_editor_property(k,v)
  T.import_asset_tasks([task])
  mesh=unreal.load_asset(folder+"/Medivac");assert mesh.get_editor_property("skeleton").get_path_name()==skelpath
  body=unreal.load_asset(folder+"/Materials/M_Body");assert body
  slots=list(mesh.get_editor_property("materials"))
  for slot in slots:slot.set_editor_property("material_interface",body)
  mesh.set_editor_property("materials",slots);save(mesh);save(mesh.get_editor_property("skeleton"))
  receipt["units"]["Medivac"]["body_cleanup"]="Only two source OPAQUE Medivac body regions; glow/displacement excluded"
 assert set(receipt["units"])=={"Marine","Firebat","Zergling","Hydralisk","Ultralisk","Medivac","MarineDeath","ZerglingDeath","HydraliskDeath"}
 for unit,entry in receipt["units"].items():
  if unit.endswith("Death"):assert "Death" in entry["aliases"],unit
  mesh=unreal.load_asset(entry["mesh"]);assert isinstance(mesh,unreal.SkeletalMesh),unit
  skel=mesh.get_editor_property("skeleton");assert skel,unit+" missing saved skeleton"
  for label,info in entry["aliases"].items():
   clip=unreal.load_asset(info["path"])
   assert isinstance(clip,unreal.AnimSequence) and clip.get_play_length()>0,(unit,label)
   assert clip.get_editor_property("skeleton")==skel,(unit,label,"skeleton mismatch")
   if "source_duration" in info:assert abs(clip.get_play_length()-info["source_duration"])<.04,(unit,label,"duration mismatch")
 receipt["verification_stage"]=stage
 receipt["success"]=True
except Exception as exc:
 receipt["success"]=False;receipt["errors"].append(str(exc));raise
finally:
 (A/"gameplay-animations-receipt.json").write_text(json.dumps(receipt,indent=2))
unreal.log("SC2_GAMEPLAY_ANIMATIONS_COMPLETE")

