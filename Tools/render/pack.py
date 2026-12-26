# Assemble les rendus : bandes d'images pour les potards, façade en JPEG.
import sys, os
from PIL import Image
src, dst = sys.argv[1], sys.argv[2]
for n in ('ivory','black','global','micro'):
    fr=[]; i=0
    while os.path.exists(f'{src}/{n}_{i:02d}.png'): fr.append(Image.open(f'{src}/{n}_{i:02d}.png').convert('RGBA')); i+=1
    w,h=fr[0].size; s=Image.new('RGBA',(w*len(fr),h))
    for k,f in enumerate(fr): s.paste(f,(k*w,0))
    s.save(f'{dst}/{n}.png',optimize=True)
for n in ('lever','tip','oct_up','oct_dn','off_up','off_dn'): Image.open(f'{src}/{n}.png').convert('RGBA').save(f'{dst}/{n}.png',optimize=True)
if os.path.exists(f'{src}/panel.png'): Image.open(f'{src}/panel.png').convert('RGB').save(f'{dst}/panel.jpg',quality=93,subsampling=0)
