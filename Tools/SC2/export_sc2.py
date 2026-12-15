import sys,json,math
from pathlib import Path
import bpy
from mathutils import Matrix
sys.path.insert(0,'/mnt/avalanche_old/starcraft-pov/tools')
import m3studio
m3studio.register()
root=Path('/mnt/avalanche_old/starcraft-pov/assets')
models=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else ['zergling','marine','medivac','hydralisk','ultralisk','firebat','bunker']

def sample_poses(rig,actions):
 samples={}
 rig.animation_data_create()
 for action in actions:
  rig.animation_data.action=None
  for bone in rig.pose.bones: bone.matrix_basis=Matrix.Identity(4)
  rig.animation_data.action=action
  start,end=action.frame_range
  for frame in sorted(set([math.floor(start),math.floor((start+end)/2),math.ceil(end)])):
   bpy.context.scene.frame_set(frame);bpy.context.view_layer.update()
   samples[(action.name,frame)]={b.name:tuple(v for row in b.matrix for v in row) for b in rig.pose.bones if b.name!='SC2Root'}
 return samples

for model in models:
 bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
 for a in list(bpy.data.actions):bpy.data.actions.remove(a)
 p=next((root/'raw').rglob(model+'.m3'))
 getattr(bpy.ops.m3,'import')(filepath=str(p),get_rig=True,get_anims=True,get_mesh=True,get_effects=False)
 # M3Studio creates auxiliary hit-test shapes as MESH objects too.
 # They are not render geometry and must never enter Unreal FBX.
 for ob in list(bpy.context.scene.objects):
  if ob.type=='MESH' and not ob.m3_mesh_export:
   bpy.data.objects.remove(ob,do_unlink=True)
 rigs=[o for o in bpy.context.scene.objects if o.type=='ARMATURE'];assert len(rigs)==1
 rig=rigs[0];actions=list(bpy.data.actions)
 before=sample_poses(rig,actions)
 old_roots=[b.name for b in rig.data.bones if b.parent is None]
 original_action=rig.animation_data.action
 rig.animation_data.action=None;bpy.context.scene.frame_set(0)
 bpy.context.view_layer.objects.active=rig
 bpy.ops.object.mode_set(mode='EDIT')
 new_root=rig.data.edit_bones.new('SC2Root');new_root.head=(0,0,0);new_root.tail=(0,1,0);new_root.roll=0;new_root.use_deform=True
 for name in old_roots:
  bone=rig.data.edit_bones[name];bone.parent=new_root;bone.use_connect=False
 bpy.ops.object.mode_set(mode='OBJECT')
 assert [b.name for b in rig.data.bones if b.parent is None]==['SC2Root']
 after=sample_poses(rig,actions)
 max_error=max(abs(x-y) for key in before for name in before[key] for x,y in zip(before[key][name],after[key][name]))
 assert max_error<1e-5,(model,max_error)
 rig.animation_data.action=original_action;bpy.context.scene.frame_set(0)
 # Avoid Unreal's special-case removal of an object literally called Armature.
 rig.name=model+'_Rig';rig.data.name=model+'_Skeleton'
 out=root/'converted'/model;out.mkdir(parents=True,exist_ok=True)
 bpy.ops.wm.save_as_mainfile(filepath=str(out/(model+'.blend')))
 bpy.ops.export_scene.fbx(filepath=str(out/(model+'.fbx')),object_types={'ARMATURE','MESH'},add_leaf_bones=False,armature_nodetype='NULL',bake_anim=True,bake_anim_use_all_actions=True,bake_anim_use_nla_strips=False,axis_forward='-Y',axis_up='Z')
 metadata={'objects':[(o.name,o.type,list(o.dimensions)) for o in bpy.context.scene.objects],'actions':[(a.name,list(a.frame_range)) for a in actions],'single_root':'SC2Root','original_roots':old_roots,'pose_samples':len(before),'max_pose_matrix_error':max_error,'bones':len(rig.data.bones),'mesh_vertices':sum(len(o.data.vertices) for o in bpy.context.scene.objects if o.type=='MESH')}
 (out/'metadata.json').write_text(json.dumps(metadata,indent=2));print('SINGLE_ROOT_VERIFIED',model,json.dumps({k:metadata[k] for k in ['original_roots','pose_samples','max_pose_matrix_error','bones','mesh_vertices']}),flush=True)
