# AdaptAffix

[AdaptAffix 2.18.1 experimental](v2/README.md) supports dynamic candidates and local user corrections. The documentation below covers the original pair scorer.

Which word fits the sentence? AdaptAffix scores alternatives from a vocabulary of easily confused words. It learns from plain UTF-8 text on a CPU. It requires a C++17 compiler, make and a shell. No neural runtime or pretrained weights are required.

## Try it

From the repository root:

```sh
make
make test
./adaptaffix train examples/pairs.txt base.aff < examples/train.txt
./adaptaffix score examples/pairs.txt base.aff < examples/candidates.txt
```

| Candidate | Example score |
|---|---:|
| yarın sabah buluşalım | −0.130869 |
| yakın sabah buluşalım | −0.584741 |

The example favors “tomorrow morning” over “near morning”. These numbers illustrate the included six-line toy corpus. They convey no general accuracy guarantee.

## Bring your own language

1. Put one **pair** of tokens on each line. Tokens must be unique across the file. Keep the same order when reloading a checkpoint.
2. Provide one correct sentence per line. Normalize case, apostrophes and punctuation consistently before training and scoring. Tokens are separated by whitespace. Use valid UTF-8 with consistent Unicode normalization.
3. Pass original and candidate sentences as separate lines. Compare variants that differ only by a swap within a pair. Choose the higher score only if the gain exceeds a margin calibrated on your own validation set. Preserve the original on ties.
4. To continue learning from domain examples:

```sh
./adaptaffix tune examples/pairs.txt base.aff updated.aff 0.04 < examples/train.txt
./adaptaffix score examples/pairs.txt updated.aff < examples/candidates.txt
```

Use distinct checkpoint paths. A model contains weights and optimizer history. Keep models trained on sensitive text private. This program reads local files and standard input only.

## Inside the classifier

For each known word, the training label is its position in the pair. The model hides that token and uses these features:

- a pair-specific bias and the nearest three words on each side, with position
- the two immediate neighbors together
- the first and last 2, 3 and 4 Unicode code points of the nearest two words on each side when the fragment is shorter than the word

Character fragments are surface clues. They are not a morphological analysis. A logistic classifier learns each decision by online AdaGrad, with default learning rate 0.12. All pairs share 2²³ hashed slots. Each stores two floats, for about 64 MiB before other allocations. Hash collisions can affect predictions. Sparse text checkpoints start with AFF1, a pair-list checksum and slot count. The checksum is an accidental mismatch check.

## Reading the output

Each line yields the sum of base-10 log probabilities of the observed pair members given their local contexts. Higher is better within a candidate set. No recognized tokens gives zero. Do not rank arbitrary sentences by this sum. It depends on how many targets occur. There is no speech recognizer, spelling candidate generator, or language identification step.

Test both repair rate and clean-text damage. Include names, dates, negations and uncommon statements. Keep actions such as deletion behind separate confirmation. The model predicts usage patterns and cannot verify speaker intent.

## Contributing

Please include an example and a regression test. Use invented or openly licensed samples and never commit personal transcripts or trained checkpoints.
