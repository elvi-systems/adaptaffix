# Rank suggestions locally

Use this optional C++17 header when the host already has a set of text edits and can supply numerical evidence for each. The host owns the features, the model and the final decision. The existing CLI and its agreement rules stay unchanged.

## Example

Save the following example as example.cpp next to rank.hpp. Run `c++ -std=c++17 example.cpp && ./a.out`. The example suggests edit 7 for tokens [0,2). The remaining token stays unchanged.

```cpp
#include "rank.hpp"
#include <cstdio>
int main() {
  aff::RankModel model{};
  model.weights[1] = 2048; // illustrative coefficient of 2
  aff::RankModel::Features x{};
  x[0] = 1024; // illustrative feature of 1
  aff::ReviewPath<64> path;
  if (!path.reset(3)) return 1;
  for (int i = 2; i >= 0; --i) {
    if (!path.begin(i)) return 1;
    if (i == 0 && !path.offer(2, 7, model, x, 1536)) return 1;
  }
  return path.suggestions([](std::size_t start, std::size_t end, std::uint32_t id) {
    std::printf("%zu %zu %u\n", start, end, static_cast<unsigned>(id));
  }) ? 0 : 1;
}
```

## Fit your own weights

The optional trainer requires Python and NumPy. Keep user examples private. Use explicitly reviewed edits or compare candidate edits to disjoint reference transcripts. Label an edit 1 when it reduces that item's word error count and 0 otherwise. Do not use the model's own unverified predictions as labels.

Store floating-point features of shape [N,34] for RankModel or [N,39] for PhraseRank and labels of shape [N] in a local NPZ with keys `features` and `labels`. Use stable feature units and ordering in training and deployment. Example inputs include the availability and scores of several candidate sources, spelling distance, phonetic similarity, word lengths and local frequency differences. Exclude references and identifiers from features. Keep all variants of a recording in the same split.

Run `python fit_rank.py train.npz --penalty 0.1`. The output contains 35 or 40 integers, beginning with the intercept. Copy them into model.weights in order. Keep a separate validation split for choosing the penalty and acceptance threshold. Keep original text when evidence is insufficient. Missing candidate sources can materially change the result. Validate each supported combination.

## Integration details

- Convert weights, input features and threshold to signed 16-bit Q10 by multiplying by 1,024 and rounding to nearest, ties to even. Reject out-of-range values. The dot product uses a signed 64-bit accumulator in Q20. Scores are logits.
- Start at the last original token and call begin once for every position, including positions without edits. Supply an exclusive end and a nonzero candidate ID. Check every return value. On failure discard the block. The host must validate protected tokens and command semantics before offering edits.
- A successful offer means the proposal was processed. Only suggestions emits the chosen nonoverlapping edits, ordered by their original indices. Keep the input on ties, then prefer the first candidate offered. Never silently execute an action based on a suggestion.
- The header allocates no heap storage itself. Weights take 70 or 80 bytes. The path for 256 tokens takes 3,616 bytes on the measured x86-64 build. Candidate features, the ID mapping, text and lookup tables are separate costs.
- The package contains a toy test and a fitter. Private training examples, production weights and speech recognition are outside this release.
