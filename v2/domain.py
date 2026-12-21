"""Build optional small domain collocations from independent clean training text."""
from collections import Counter,defaultdict
import sys
bi=defaultdict(Counter)
for s in sys.stdin:
    w=s.split()
    for a,b in zip(w,w[1:]):
        bi[a,'r'][b]+=1
        bi[b,'l'][a]+=1
for (a,side),c in sorted(bi.items(),key=lambda item:-sum(item[1].values()))[:8192]:
    for b,n in c.most_common(12):
        if n>=4:print(a,side,b,n)
