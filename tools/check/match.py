import numpy as np, glob, re
from PIL import Image
T=np.load('/home/claude/work/ref/thumbs.npy',mmap_mode='r').astype(np.int16) if False else np.load('/home/claude/work/ref/thumbs.npy',mmap_mode='r')
def ares(f):
    a=np.asarray(Image.open('/home/claude/work/sx/all/f_%d.ppm'%f))[11:235,193:1217]
    return Image.fromarray(a).resize((256,224))
res=[]; prev=0
for f in range(1000,75001,250):
    try: im=ares(f)
    except: continue
    t=np.asarray(im.resize((64,56))).astype(np.int32)
    lo=max(prev, f-4000); hi=min(len(T), f+200)
    seg=np.asarray(T[lo:hi]).astype(np.int32)
    d=np.abs(seg-t).mean(axis=(1,2,3))
    k=int(d.argmin()); r=lo+k; prev=max(prev,r-300)
    res.append((f,r,float(d[k])))
    print(f,r,f-r,'%.1f'%d[k],flush=True)
np.save('/home/claude/work/ref/match.npy',np.array(res))
