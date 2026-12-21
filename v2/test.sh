#!/usr/bin/env bash
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -r -- "$tmp"' EXIT
echo 'bu cümle hariç' > "$tmp/tr.exclude"
{
 for i in {1..150};do
    printf 'tr\tyarın sabah erken kalkalım\ntr\ten yakın durak hangisi\ntr\tbugün kitap okuyorum\ntr\tbu cümle hariç\n'
 done
} | ./collect "$tmp" 2>"$tmp/log"
grep -q 'excluded 150' "$tmp/log"
! grep -q 'hariç' "$tmp/tr.words"
mem=$tmp/m.journal
confirm(){ printf '%s\n' "$1"|./aff2 "$tmp/tr" tr learn "$mem" "$2" "$3"; }
predict(){ printf '%s\n' "$1"|./aff2 "$tmp/tr" tr predict - 0 99 "$mem"; }
confirm 'ben yakın sabah gideceğim' 1 yarın
test "$(predict 'ben yakın sabah gideceğim')" = 'ben yarın sabah gideceğim'
test "$(predict 'en yakın durak hangisi')" = 'en yakın durak hangisi'
confirm 'ben yakın sabah gideceğim' 1 yakın
test "$(predict 'ben yakın sabah gideceğim')" = 'ben yakın sabah gideceğim'
confirm 'iş için menestik aldım' 2 mnestic
test "$(predict 'iş için menestik aldım')" = 'iş için mnestic aldım'
test "$(predict 'bunu silme 2026')" = 'bunu silme 2026'
if ./aff2 "$tmp/tr" tr predict /dev/null 1 0 </dev/null 2>/dev/null;then exit 1;fi
# An unseen spelling can enter the shortlist without configuring a pair.
echo 'yarın sabah erken kalkalım' > "$tmp/contexts"
for i in {1..200};do echo 'yarın sabah erken kalkalım'; done |python domain.py > "$tmp/tr.domain"
test -s "$tmp/tr.domain"
test "$(echo 'yarın sabah erkan kalkalım' | ./aff2 "$tmp/tr" tr predict - 0 1)" = 'yarın sabah erken kalkalım'
${CXX:-c++} -std=c++17 span_test.cpp -o "$tmp/check"
printf "P 10 yarın sabah erken\nP 3 yarın silme\nE 2 a e\n" > "$tmp/tr.phrases"
"$tmp/check" "$tmp/tr"
# Multiple noisy decodes of one source only count once.
printf "a\tkitab\tkitap\na\tkitab\tkitap\nb\tkitab\tkitap\n" > "$tmp/pairs"
python phrases.py demo.txt "$tmp/pairs" | grep -qx "E 2 b p"
# A confirmed veto at position 2 must suppress an overlapping 3-input edge.
printf 'P 100 yarın sabah erken\n' > "$tmp/tr.phrases"
echo 'ya rınsabah erken' | ./aff2 "$tmp/tr" tr learn "$tmp/veto" 2 erken
python - "$tmp/toy.aff" <<'PY'
import sys
open(sys.argv[1],'wb').write(b'AAF2'+bytes(34498*4))
PY
echo 'ya rınsabah erken' | ./aff2 "$tmp/tr" tr dump "$tmp/toy.aff" 8 1 | grep -q '0 3 .*respacing yarın sabah erken'
if echo 'ya rınsabah erken' | ./aff2 "$tmp/tr" tr dump "$tmp/toy.aff" 8 1 "$tmp/veto" | grep -q '0 3 '; then exit 1; fi
printf 'P 128 bir ay\nP 128 yarın sabah\n' > "$tmp/tr.phrases"
for mode in 8 14; do
    printf 'biray\nyarınsabah\n' | ./aff2 "$tmp/tr" tr predict "$tmp/toy.aff" "$mode" 1 > "$tmp/out$mode"
done
printf 'bir ay\nyarın sabah\n' | diff - "$tmp/out8"
printf 'biray\nyarın sabah\n' | diff - "$tmp/out14"
echo 'ok'
# Mode 18 never silently applies a new segment proposal.
if echo 'yarınsabah' | ./aff2 "$tmp/tr" tr predict "$tmp/toy.aff" 18 3.25; then exit 1; fi
printf 'yarınsabaherken\nyarınsabah\n' | ./aff2 "$tmp/tr" tr dump "$tmp/toy.aff" 18 3.25 > "$tmp/review"
grep -q 'seam yarın sabah erken;' "$tmp/review"
grep -q 'seam yarın sabah;' "$tmp/review"
echo 'yarınsabah' | ./aff2 "$tmp/tr" tr learn "$tmp/keep" 0 yarınsabah
test -z "$(echo 'yarınsabah' | ./aff2 "$tmp/tr" tr dump "$tmp/toy.aff" 18 3.25 "$tmp/keep")"
test -z "$(echo '2yarınsabah' | ./aff2 "$tmp/tr" tr dump "$tmp/toy.aff" 18 3.25)"
echo 'Review checks passed'
