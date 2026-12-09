# reference PNGs at given frames (one run)
import sys, numpy as np
sys.path.insert(0,'/home/claude/sapphire_cd32x/tools')
from pcehost import Host
from PIL import Image
W='/home/claude/work'; want=sorted(set(int(x) for x in sys.argv[1:])); N=want[-1]+1
h=Host(W+'/core/mednafen_pce_libretro.so',W+'/disc/sapphire.cue',W+'/sys')
masks=np.fromfile(W+'/inp_playL.u16','<u2'); P=np.fromfile(W+'/pokes_playL.u32','<u4').reshape(-1,3)
pk={}
for f,a,v in P: pk.setdefault(int(f),[]).append((int(a),int(v)))
ws=set(want)
for f in range(N):
    for a,v in pk.get(f,[]):
        if a<0x2000: h.ram()[a]=v
        else: h.lib.rampoke(a-0x2000,v)
    m=int(masks[f]); h.held={b for b in range(16) if m>>b&1}; h._step(); h.held=set()
    if f in ws: h.screenshot(W+'/ref/x_%d.png'%f)
