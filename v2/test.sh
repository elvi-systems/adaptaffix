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
"$tmp/check" "$tmp/tr"
echo 'ok'
