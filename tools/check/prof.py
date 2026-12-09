import sys,subprocess,bisect,collections
elf,pf=sys.argv[1],sys.argv[2]
syms=[]
for l in subprocess.run(['/opt/toolchains/sega/sh-elf/bin/sh-elf-nm','-n',elf],capture_output=True,text=True).stdout.split('\n'):
    p=l.split()
    if len(p)==3 and p[1] in 'tTwW': syms.append((int(p[0],16),p[2]))
addrs=[a for a,_ in syms]
def name(a):
    a&=0x1FFFFFFF
    for base in (a, a|0x20000000):
        i=bisect.bisect_right(addrs,a)-1
        if i>=0: return syms[i][1]
    return '?'
tot={'M':collections.Counter(),'S':collections.Counter()}
for l in open(pf):
    c,a,n=l.split(); tot[c][name(int(a,16))]+=int(n)
for c in 'MS':
    T=sum(tot[c].values()); print(c,'total',T)
    for k,v in tot[c].most_common(int(sys.argv[3]) if len(sys.argv)>3 else 14): print('  %5.1f%% %s'%(100*v/T,k))
