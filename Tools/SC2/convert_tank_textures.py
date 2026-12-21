"""Convert local licensed tank textures; never add generated files to Git."""
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[3]/'assets'
output=root/'converted/playable_tank'; output.mkdir(parents=True,exist_ok=True)
for role in ('diffuse','emissive'):
 source=next((root/'library').rglob('siegetank_'+role+'.dds'))
 Image.open(source).convert('RGB').save(output/(role+'.png'))

Image.open(next((root/'library').rglob('tank_treads.dds'))).convert('RGB').save(output/'treads.png')
