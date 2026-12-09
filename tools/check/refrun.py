# the reference (Mednafen) through playL: every frame a 80x56 thumbnail (RGB) into thumbs.npy, a full PNG every 250
import sys, numpy as np
sys.path.insert(0,'/home/claude/sapphire_cd32x/tools')
from pcehost import Host
from PIL import Image
W='/home/claude/work'; N=int(sys.argv[1])
h=Host(W+'/core/mednafen_pce_libretro.so',W+'/disc/sapphire.cue',W+'/sys')
masks=np.fromfile(W+'/inp_playL.u16','<u2'); P=np.fromfile(W+'/pokes_playL.u32','<u4').reshape(-1,3)
pk={}
for f,a,v in P: pk.setdefault(int(f),[]).append((int(a),int(v)))
th=np.zeros((N,56,64,3),np.uint8)
for f in range(N):
    for a,v in pk.get(f,[]):
        if a<0x2000: h.ram()[a]=v
        else: h.lib.rampoke(a-0x2000,v)
    m=int(masks[f]); h.held={b for b in range(16) if m>>b&1}; h._step(); h.held=set()
    fr=h.frame.astype(np.uint32)
    rgb=np.dstack([((fr>>11)&31)*255//31,((fr>>5)&63)*255//63,(fr&31)*255//31]).astype(np.uint8)
    th[f]=np.asarray(Image.fromarray(rgb[11:235]).resize((64,56)))
    if f%250==0: Image.fromarray(rgb).save(W+'/ref/r_%d.png'%f)
    if f%5000==0: print(f,flush=True)
np.save(W+'/ref/thumbs.npy',th)
