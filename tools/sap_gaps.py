import sys, statistics
from collections import Counter
for f in sys.argv[1:]:
    L=[l.split('swaps ')[1].strip() for l in open(f,errors='ignore') if '  swaps ' in l]
    s=''.join(L); g=[]; last=None
    for i,c in enumerate(s):
        if c=='|':
            if last is not None: g.append((last,i-last))
            last=i
    for a,b,nm in ((1000,6600,'intro'),(6600,9000,'title'),(9000,15480,'stage 1')):
        x=[d for st,d in g if a<=st<b]
        ch=sum(1 for i in range(1,len(x)) if x[i]!=x[i-1])
        print('%-6s %-8s %5.1f/s  gap mean %.2f sd %.2f  gap changes %4d (%.0f%% of pictures)  top %s'%(f.split('/')[-2],nm,len(x)/((b-a)/59.92),statistics.mean(x),statistics.pstdev(x),ch,100*ch/len(x),Counter(x).most_common(4)))
