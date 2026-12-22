# Review a spelling change across word boundaries

Use this optional C++17 scoring primitive when a recognizer already supplies alternatives for one utterance. It has no model dependencies or mutable state. The caller owns retrieval, tokenization, evidence and the review UI. The CLI remains unchanged.

```cpp
#include "phrase_vote.hpp"
#include <iostream>
int main() {
  // Two tokens into one, one unknown input, no unknown output.
  aff::PhraseVote evidence{2,1,1,0, 0,1, 1,2, 0,31, 0,0,3,0};
  if (auto s = evidence.score(true)) std::cout << *s << '\n'; // 6
}
```

Compile with `c++ -std=c++17 -I. example.cpp -o example` in the v2 directory.

## Build the evidence

1. Keep the unchanged transcript as the default. Only use one to three editable source and target tokens, with at least one multiword side. Pass false for eligibility when either side touches numbers, negation, protected commands or unknown policy. Never use another recording or a reference transcript as input.
2. Count words absent from a separate unigram dictionary on each side. Compute character Levenshtein distance after phonetic folding and removing spaces, then separately on the original normalized strings including spaces. Reject folded distances over three or original distances over five. Use Unicode characters for distance.
3. Deduplicate alternative transcripts by token sequence. Each alternative votes once if the proposed change strictly decreases whole-utterance word edit distance to that alternative. Missing alternatives or zero votes yield no score.
4. Supply corpus counts of the source and target phrases followed by the two external bigram counts before and after. Missing counts are zero. Use the same counting convention during calibration and replay.

Start with the base-two log ratio of smoothed target to source counts, adding one to each. Add six per extra output token and four per unknown token removed. Subtract twice each distance. Add the change in the sum of log2(count + 1) for the two boundary bigrams and three per vote. Treat the result as a ranking value. Tune cutoffs with separate users and recordings.

## Scope

One exploratory configuration at a strict cutoff above ten reduced 722 errors to 719 on 4,494 words. All three gains came from one hard Turkish transcript. Several methods tied on development and the reported configuration was identified after inspecting replay. The result is not an independent validation. A larger phrase bank changes the scores. Do not use this threshold for automatic rewrites. No language data or speech recordings are distributed.
