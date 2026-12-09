import sys, numpy as np, ctypes as C
sys.path.insert(0,'/home/claude/sapphire_cd32x/tools')
from pcehost import Host
W='/home/claude/work'; want=set(int(x) for x in sys.argv[1:]); N=max(want)+1
h=Host(W+'/core/mednafen_pce_libretro.so',W+'/disc/sapphire.cue',W+'/sys')
masks=np.fromfile(W+'/inp_playL.u16','<u2'); P=np.fromfile(W+'/pokes_playL.u32','<u4').reshape(-1,3)
pk={}
for f,a,v in P: pk.setdefault(int(f),[]).append((int(a),int(v)))
lb=(C.c_uint16*(512*3))()
for f in range(N):
    for a,v in pk.get(f,[]):
        if a<0x2000: h.ram()[a]=v
        else: h.lib.rampoke(a-0x2000,v)
    m=int(masks[f]); h.held={b for b in range(16) if m>>b&1}; h._step(); h.held=set()
    if f in want:
        h.lib.dumplines(lb); ln=np.frombuffer(bytes(lb),np.uint16).reshape(512,3)[:224].astype(int)
        bands=[]; 
        for y in range(224):
            k=(ln[y,0],(ln[y,1]-y)&0x1FF,ln[y,2])
            if not bands or bands[-1][1]!=k: bands.append((y,k))
        print(f,' '.join('%d:X%d,Y%d,CR%x'%(y,*k) for y,k in bands))
