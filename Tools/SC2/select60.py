from pathlib import Path
import json,os
r=Path('/mnt/avalanche_old/starcraft-pov/assets');paths=set((r/'all-files.txt').read_text().splitlines());sizes={p:int(n) for n,p in (l.split('\t',1) for l in (r/'catalog-sizes.tsv').read_text().splitlines())}
units={'terran':'marine marauder firebat ghost reaper hellion siegetank thor vikingfighter medivac','zerg':'zergling baneling roach ravager hydralisk lurker mutalisk corruptor ultralisk queen','protoss':'zealot stalker sentry adept hightemplar darktemplar immortal colossus archon phoenix'}
buildings={'terran':'commandcenter supplydepot barracks engineeringbay bunker factory starport armory fusioncore refinery','zerg':'hatchery spawningpool evolutionchamber roachwarren banelingnest hydraliskden infestationpit spire ultraliskcavern spinecrawler','protoss':'nexus pylon gateway forge cyberneticscore photoncannon roboticsfacility stargate twilightcouncil templararchives'}
a=[]
for kind,groups in [('units',units),('buildings',buildings)]:
 for race,names in groups.items():
  for name in names.split():
   filename='darktemplar_00' if name=='darktemplar' else name
   p=f'mods\\liberty.sc2mod\\base.sc2assets\\assets\\{kind}\\{race}\\{name}\\{filename}.m3'
   assert p in paths,p
   a.append({'race':race,'kind':kind,'name':name,'path':p,'bytes':sizes[p]})
   src=r/'raw'/p.replace('\\','/');dest=r/'library'/p.replace('\\','/')
   if src.exists() and not dest.exists():dest.parent.mkdir(parents=True,exist_ok=True);os.link(src,dest)
assert len(a)==60
(r/'scoped60-manifest.json').write_text(json.dumps(a,indent=2));(r/'scoped60-selection.txt').write_text('\n'.join(x['path'] for x in a)+'\n')
print('PRIMARY MODELS',len(a),'BYTES',sum(x['bytes'] for x in a))
