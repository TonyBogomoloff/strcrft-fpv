import sys,types,importlib,json
from pathlib import Path
addon=Path('/mnt/avalanche_old/starcraft-pov/tools/blender-3.6.23-linux-x64/3.6/scripts/addons/io_scene_fbx')
package=types.ModuleType('io_scene_fbx');package.__path__=[str(addon)];sys.modules['io_scene_fbx']=package
parse=importlib.import_module('io_scene_fbx.parse_fbx').parse
root=Path('/mnt/avalanche_old/starcraft-pov/assets/converted');reports=[]
for model in (sys.argv[1:] or ['zergling','marine','medivac','hydralisk','ultralisk','firebat','bunker']):
 tree,version=parse(str(root/model/(model+'.fbx')))
 objects=next(e for e in tree.elems if e.id==b'Objects').elems
 connections=next(e for e in tree.elems if e.id==b'Connections').elems
 models={e.props[0]:e for e in objects if e.id==b'Model'}
 bones={k:e for k,e in models.items() if e.props[2]==b'LimbNode'}
 parents={e.props[1]:e.props[2] for e in connections if e.props[0]==b'OO' and e.props[1] in models and (e.props[2] in models or e.props[2]==0)}
 roots=[e.props[1].decode(errors='replace').split('\x00')[0] for k,e in bones.items() if parents.get(k) not in bones]
 stacks=[e.props[1].decode(errors='replace').split('\x00')[0] for e in objects if e.id==b'AnimationStack']
 metadata=json.loads((root/model/'metadata.json').read_text())
 report={'model':model,'fbx_version':version,'bone_count':len(bones),'bone_roots':roots,'animation_stacks':len(stacks),'source_actions':len(metadata['actions']),'geometry_count':sum(e.id==b'Geometry' and e.props[2]==b'Mesh' for e in objects),'max_pose_matrix_error':metadata.get('max_pose_matrix_error')}
 assert roots==['SC2Root'],report
 assert len(stacks)==len(metadata['actions']),report
 assert len(bones)==metadata['bones'],report
 print(json.dumps(report),flush=True);reports.append(report)
(root/'single-root-validation.json').write_text(json.dumps(reports,indent=2))
