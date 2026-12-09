import sys, numpy as np, ctypes as C
sys.path.insert(0,'/home/claude/sapphire_cd32x/tools')
from pcehost import Host
W='/home/claude/work'; N=75000
h=Host(W+'/core/mednafen_pce_libretro.so',W+'/disc/sapphire.cue',W+'/sys')
masks=np.fromfile(W+'/inp_playL.u16','<u2'); P=np.fromfile(W+'/pokes_playL.u32','<u4').reshape(-1,3)
pk={}
for f,a,v in P: pk.setdefault(int(f),[]).append((int(a),int(v)))
lb=(C.c_uint16*(512*3))(); out=np.zeros((N,2),np.int16)
for f in range(N):
    for a,v in pk.get(f,[]):
        if a<0x2000: h.ram()[a]=v
        else: h.lib.rampoke(a-0x2000,v)
    m=int(masks[f]); h.held={b for b in range(16) if m>>b&1}; h._step(); h.held=set()
    h.lib.dumplines(lb); ln=np.frombuffer(bytes(lb),np.uint16).reshape(512,3)[:224].astype(int)
    v=(ln[:,1]-np.arange(224))&0x1FF   # (hm 0x1FF; stages use 512-line maps)
    ch=np.flatnonzero(np.diff(v)!=0)+1
    out[f]=(1+len(ch), ch[-1] if len(ch) else 0)
np.save(W+'/ref/bands.npy',out)
