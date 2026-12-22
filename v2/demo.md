# Five-minute tour

[Compare suggestions from two sources](review.md)

The Linux release includes a toy pack trained on the 30 invented Turkish lines in demo.txt. It exists for interface checks only. Its predictions do not represent benchmark accuracy. The C++ scorer requires no network, Python or microphone.

From the extracted directory, run these commands in Bash.

```bash
umask 077
echo 'yarın sabah erkan kalkalım' | ./aff2 demo/tr tr predict - 0 1
echo 'yarın sabah erkan kalkalım' | ./aff2 demo/tr tr dump demo/model.aff 3 0
echo 'ben yakın sabah gideceğim' | ./aff2 demo/tr tr learn demo/local.journal 1 yarın
echo 'ben yakın sabah gideceğim' | ./aff2 demo/tr tr predict demo/model.aff 3 99 demo/local.journal
echo 'en yakın durak hangisi' | ./aff2 demo/tr tr predict demo/model.aff 3 99 demo/local.journal
```

The first command uses the n-gram ranker. The second lists candidates as position, replacement, n-gram, affix, attention and cascade scores. The last two check that a correction only overrides a matching context. The high threshold isolates explicit feedback. The journal is plaintext and stays local.

## Rebuild the toy pack

From a source checkout, enter v2 and run make. Then use Python 3, CPU PyTorch and NumPy to create the files. The small pack is intentionally repetitive. Do not evaluate on its own training examples.

```bash
mkdir demo
touch demo/tr.exclude
for i in {1..100}; do cat demo.txt; done > demo/contexts
sed 's/^/tr\t/' demo/contexts | ./collect demo
python3 domain.py < demo/contexts > demo/tr.domain
./aff2 demo/tr tr sample < demo/contexts > demo/examples
python3 train.py demo/model.aff demo/examples
./aff2 demo/tr tr parity demo/model.aff 1 0 < demo/model.aff.parity
```

## Inspect a missing space

```bash
echo 'yarınsabah erken' | ./aff2 demo/tr tr dump demo/model.aff 5 1
echo 'yarınsabah erken' | ./aff2 demo/tr tr predict demo/model.aff 5 1
```

The split edge emits two words for input token zero. The cutoff of 1 is for this toy example only.

## Recover two missing spaces

```bash
cat demo.txt demo.txt | python phrases.py /dev/stdin demo/toy.tsv > demo/tr.phrases
echo 'yarınsabaherken' | ./aff2 demo/tr tr predict demo/model.aff 8 1
```

Expected output is `yarın sabah erken`. The toy TSV is supplied in the Linux archive. To reproduce it from source, create two tab-separated rows with IDs toy1 and toy2, both with erkan as the input and erken as the correction. These are invented for this demonstration only.

## Try mode 14

```sh
echo 'yarınsabaherken' | ./aff2 demo/tr tr predict demo/model.aff 14 1
```

All three words are longer than two letters. The new guard leaves this split unchanged.

## Compare full and partial repeats

```sh
for mode in 14 16; do
  {
    for i in 1 2 3 4 5; do printf 'yarın sabah erken yola çıkalım beraber '; done
    echo 'yarın sabah erken yola'
  } | ./aff2 demo/tr tr predict demo/model.aff "$mode" 99
done
```

Mode 14 keeps the four-word tail after the first complete copy. Mode 16 removes the matching tail as well.
