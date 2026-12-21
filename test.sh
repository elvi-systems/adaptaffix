#!/usr/bin/env bash
set -eu
d=$(mktemp -d)
trap 'rm -f "$d"/*; rmdir "$d"' EXIT
p=examples/pairs.txt
./adaptaffix train "$p" "$d/base" < examples/train.txt
./adaptaffix score "$p" "$d/base" < examples/candidates.txt | awk 'NR==1{first=$1}END{exit !(NR==2&&first>$1)}'
./adaptaffix tune "$p" "$d/base" "$d/next" < examples/train.txt
cat examples/train.txt examples/train.txt | ./adaptaffix train "$p" "$d/all"
cmp "$d/next" "$d/all"
echo "near far" > "$d/other"
if ./adaptaffix score "$d/other" "$d/base" </dev/null 2>/dev/null; then exit 1; fi
if ./adaptaffix tune "$p" "$d/base" "$d/no" nan </dev/null 2>/dev/null; then exit 1; fi
echo 'Checkpoint, ranking and input checks passed.'
