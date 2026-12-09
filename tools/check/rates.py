import sys
L=[l.split('swaps ')[1].strip() for l in open(sys.argv[1],errors='ignore') if '  swaps ' in l]
s=''.join(L); sw=[i for i,c in enumerate(s) if c=='|']
import bisect
def rate(a,b): return (bisect.bisect_left(sw,b)-bisect.bisect_left(sw,a))/((b-a)/59.92)
st=[('stage 1',9000,21000),('stage 2',22500,37500),('stage 3',38300,52000),('stage 4',53500,66000),('stage 5',67500,74800)]
for nm,a,b in st:
    w=[(x,rate(x,x+500)) for x in range(a,b,500)]
    lo=sorted(w,key=lambda t:t[1])[:4]
    print('%-8s %5.1f/s   slowest 500-frame parts: %s'%(nm,rate(a,b),'  '.join('%d:%.1f'%t for t in lo)))
