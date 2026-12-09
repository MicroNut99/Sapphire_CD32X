# strip.py dir a b step y0 y1 out : the picture's lines y0-y1 of each frame, stacked (label left)
import sys, numpy as np
from PIL import Image, ImageDraw
D,a,b,st,y0,y1,out=sys.argv[1],*map(int,sys.argv[2:7]),sys.argv[7]
fs=[f for f in range(a,b+1,st)]; hh=(y1-y0)*2
im=Image.new('RGB',(560,hh*len(fs))); d=ImageDraw.Draw(im)
for i,f in enumerate(fs):
    try: x=np.asarray(Image.open('%s/f_%d.ppm'%(D,f)))[11:235,193:1217][y0:y1]
    except: continue
    im.paste(Image.fromarray(x).resize((512,hh)),(48,hh*i)); d.text((2,hh*i),str(f),fill=(255,255,0))
im.save(out)
