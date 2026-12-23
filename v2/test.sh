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
# A phrase journal is separate from legacy single-word memory.
journal="$tmp/phrase.journal"
decision() { printf '%s\n%s\n' "$1" "$4" | ./aff2 - tr confirm "$2" "$3"; }
apply_phrase() { echo "$1" | ./aff2 "$tmp/tr" tr predict "$tmp/toy.aff" 20 3.25 "$journal"; }
decision 'yeni men es tik bugün' 1 3 mnestic > "$journal"
test "$(apply_phrase 'yeni men es tik bugün')" = 'yeni mnestic bugün'
decision 'yeni men es tik bugün' 1 3 mnestic >> "$journal"
test "$(apply_phrase 'yeni men es tik yarın')" = 'yeni men es tik yarın'
decision 'yeni men es tik güzel' 1 3 mnestic >> "$journal"
test "$(apply_phrase 'yeni men es tik yarın')" = 'yeni men es tik yarın'
echo 'yeni men es tik yarın' | ./aff2 "$tmp/tr" tr dump "$tmp/toy.aff" 19 3.25 "$journal" | grep -q 'transfer mnestic;'
if echo 'yeni men es tik yarın' | ./aff2 "$tmp/tr" tr predict "$tmp/toy.aff" 19 3.25 "$journal" 2>/dev/null; then exit 1; fi
test "$(apply_phrase 'eski men es tik yarın')" = 'eski men es tik yarın'
decision 'yeni men es tik bugün' 1 3 'men es tik' >> "$journal"
test "$(apply_phrase 'yeni men es tik bugün')" = 'yeni men es tik bugün'
test "$(apply_phrase 'yeni men es tik yarın')" = 'yeni men es tik yarın'
decision 'yarınsabaherken' 0 1 'yarın sabah erken' > "$journal"
test "$(apply_phrase 'yarınsabaherken')" = 'yarın sabah erken'
decision 'yarınsabaherken' 0 1 'yarınsabaherken' >> "$journal"
test "$(apply_phrase 'yarınsabaherken')" = 'yarınsabaherken'
decision 'il an ver' 0 2 ilan > "$journal"
decision 'il an ver' 1 2 anver >> "$journal"
test "$(apply_phrase 'il an ver')" = 'il an ver'
for bad in 'sil' 'no' '42' '' 'bir iki üç dört beş'; do
  if decision 'yeni ses' 1 1 "$bad" 2>/dev/null; then exit 1; fi
done
if decision 'yeni ses' 1 2 ses 2>/dev/null; then exit 1; fi
if decision 'yeni ses' -1 1 ses 2>/dev/null; then exit 1; fi
echo '< > 2 yalnız' > "$journal"
if apply_phrase 'yalnız' 2>/dev/null; then exit 1; fi
for i in {1..129}; do echo '< > 1 tek bir'; done > "$journal"
if apply_phrase 'tek' 2>/dev/null; then exit 1; fi
echo 'Phrase journal checks passed'
decision 'bu defter' 0 1 şu > "$journal"
test "$(apply_phrase 'bu defter')" = 'bu defter'
decision 'bana bu defter' 1 1 şu > "$journal"
test "$(apply_phrase 'bana bu defter')" = 'bana şu defter'

# Repeated votes, protected words, ties, overlapping spans and phrase splits.
check_review() {
  test "$(printf '%s\n.\n' "$1" | ./aff2 review)" = "$2"
}
check_review $'yakın sabah\n0 0 1 3 yarın\n0 0 1 4 yarın' '.'
check_review $'yakın sabah\n0 0 1 99 yarın\n1 0 1 1 yarın' $'0 1 4 2 yarın\n.'
check_review $'hayır 2026\n0 0 1 2 evet\n1 0 1 2 evet\n0 1 2 2 bugün\n1 1 2 2 bugün' '.'
check_review $'abc\n0 0 1 2 sil\n1 0 1 2 sil' '.'
check_review $'abc\n0 0 1 1 def\n1 0 1 0.5 def' '.'
check_review $'yarınsabah erken\n0 0 2 2 yarın\n1 0 2 2 yarın\n0 0 1 3 yarın sabah\n1 0 1 3 yarın sabah' $'0 1 6 2 yarın sabah\n.'
check_review $'bir bir\n0 1 2 2\n1 1 2 2' $'1 2 4 2\n.'
for bad in '0 0 2 1 x' '-1 0 1 3 x' '1 0 1 3x' '1 0 1 nan x'; do
  if printf 'a\n%s\n.\n' "$bad" | ./aff2 review 2>/dev/null; then exit 1; fi
done
if printf 'a\n' | ./aff2 review 2>/dev/null; then exit 1; fi
echo 'Agreement checks passed'
${CXX:-c++} -std=c++17 -Wall -Wextra -pedantic rank_test.cpp -o "$tmp/test_rank"
"$tmp/test_rank"
echo 'Rank checks passed'
${CXX:-c++} -std=c++17 -Wall -Wextra -pedantic nearby_test.cpp -o "$tmp/test_nearby"
"$tmp/test_nearby"
echo 'Nearby checks passed'
${CXX:-c++} -std=c++17 -Wall -Wextra -pedantic gate_test.cpp -o "$tmp/test_gate"
"$tmp/test_gate"
python3 calibrate_test.py
${CXX:-c++} -std=c++17 -Wall -Wextra -pedantic join_test.cpp -o "$tmp/test_join"
"$tmp/test_join"
echo 'Join checks passed'
${CXX:-c++} -std=c++17 -Wall -Wextra -pedantic phrase_vote_test.cpp -o "$tmp/test_phrase_vote"
"$tmp/test_phrase_vote"
echo 'Phrase vote checks passed'
${CXX:-c++} -std=c++17 -Wall -Wextra -pedantic stable_test.cpp -o "$tmp/test_stable"
"$tmp/test_stable"
echo 'Stable alignment checks passed'
${CXX:-c++} -std=c++17 -Wall -Wextra -pedantic history_test.cpp -o "$tmp/test_history"
"$tmp/test_history"
echo 'History checks passed'
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -pedantic sequence_test.cpp -o "$tmp/sequence"
"$tmp/sequence"
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -pedantic pair_index_test.cpp -o "$tmp/pair_index"
"$tmp/pair_index"
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -pedantic form_index_test.cpp -o "$tmp/form_index"
"$tmp/form_index"
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -pedantic trusted_test.cpp -o "$tmp/trusted"
"$tmp/trusted"
echo 'Trusted vocabulary checks passed'
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -pedantic cardinal_test.cpp -o "$tmp/cardinal"
"$tmp/cardinal"
echo 'Cardinal checks passed'
