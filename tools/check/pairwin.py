# pairwin.py dir a b step offset_guess out : ares frames and the reference's best match each (thumbs), side by side
import sys, numpy as np, subprocess
from PIL import Image, ImageDraw
D,a,b,st,og,out=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4]),int(sys.argv[5]),sys.argv[6]
T=np.load('/home/claude/work/ref/thumbs.npy',mmap_mode='r')
fs=list(range(a,b+1,st)); m=[]
for f in fs:
    x=np.asarray(Image.open('%s/f_%d.ppm'%(D,f)))[11:235,193:1217]
    t=np.asarray(Image.fromarray(x).resize((256,224)).resize((64,56))).astype(np.int32)
    lo=f-og-400; seg=np.asarray(T[lo:f-og+400]).astype(np.int32); d=np.abs(seg-t).mean(axis=(1,2,3))
    m.append(lo+int(d.argmin()))
need=[r for r in m]
subprocess.run(['python3','/home/claude/scr/refshots.py']+[str(r) for r in need])
W,H=400,175
s=Image.new('RGB',(2*W,H*len(fs))); dr=ImageDraw.Draw(s)
for i,(f,r) in enumerate(zip(fs,m)):
    x=np.asarray(Image.open('%s/f_%d.ppm'%(D,f)))[11:235,193:1217]
    s.paste(Image.fromarray(x).resize((W-4,H-4)),(0,H*i))
    s.paste(Image.open('/home/claude/work/ref/x_%d.png'%r).crop((0,11,256,235)).resize((W-4,H-4)),(W,H*i))
    dr.text((2,H*i+2),'ares %d | ref %d'%(f,r),fill=(255,255,0))
s.save(out); print(list(zip(fs,m)))
