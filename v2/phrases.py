"""Build a bounded phrase and character edit pack from separate UTF-8 training data."""
from collections import Counter
from difflib import SequenceMatcher
from pathlib import Path
import argparse

def build(contexts, pairs):
    # Inputs must already be normalized. The edit rules contain no full phrases.
    counts=Counter()
    for line in contexts:
        tokens=line.split()
        for n in (2,3):
            for j in range(len(tokens)-n+1):
                phrase=tokens[j:j+n]
                if all(x.isalpha() and len(x.encode())<=32 for x in phrase) and 5<=sum(map(len,phrase))<=22:
                    counts[' '.join(phrase)]+=1
    for text,n in counts.most_common(32000):
        if n<2:break
        yield f'P {n} {text}'
    # At most one vote per prompt even if several noisy versions agree.
    edits=Counter()
    seen=set()
    for line in pairs:
        uid,bad,good=line.rstrip('\n').split('\t')
        a=bad.replace(' ','')
        b=good.replace(' ','')
        for tag,i,j,k,l in SequenceMatcher(None,a,b,autojunk=False).get_opcodes():
            if tag=='equal' or max(j-i,l-k)>2:continue
            x,y=a[i:j],b[k:l]
            if not (x+y).isalpha() or (uid,x,y) in seen:continue
            seen.add((uid,x,y))
            edits[x,y]+=1
    for (x,y),n in edits.most_common(64):
        yield f'E {n} {x or "-"} {y or "-"}'

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('contexts',type=Path)
    p.add_argument('pairs',type=Path,help='Prompt ID, noisy text and clean text, separated by tabs')
    args=p.parse_args()
    with args.contexts.open(encoding='utf8') as c,args.pairs.open(encoding='utf8') as pairs:
        for row in build(c,pairs): print(row)
