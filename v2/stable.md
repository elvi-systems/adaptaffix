# Review stable substitutions

This optional C++17 header compares token IDs from one transcript and one alternative for the same utterance. It reports an unequal diagonal only when **every** minimum word edit alignment uses that exact pair of positions. Ambiguous repetitions, deletions and insertions are skipped. This measures alignment agreement. It cannot verify the proposed word.

```cpp
#include "stable.hpp"
#include <iostream>
int main() {
    // The recognizer returned two different middle words.
    std::uint32_t first[] = {1,2,3}, second[] = {1,4,3};
    aff::StableAlignment scratch;
    bool ok = scratch.substitutions(first,3,second,3,[](std::size_t i,std::size_t j) {
        std::cout << i << " " << j << '\n';
    });
    return ok ? 0 : 1;
}
```

Compile with `c++ -std=c++17 -I. example.cpp -o example`. The example prints `1 1`. Use a common token vocabulary on both sides. The callback runs in descending source order. Do not mutate the inputs or reuse the same scratch buffer during the callback. Lengths above 96 or null pointers with positive lengths return false without any callback. Reuse the 9,603-byte workspace between comparisons. Time grows with the product of the two lengths.

## How it works

Each alignment must consume a source token exactly once by deletion or diagonal movement. Prefix and suffix distances give the total cost of a path through each crossing. When just one crossing matches the optimum and it changes a word, that substitution is mandatory. This avoids enumerating paths and requires no integer path counts.

## Optional ranking

Filter protected tokens and numbers on both sides. For each alternative, use the same left and right neighbors from the initial transcript. Build `aff::StableDelta{log_frequency, association, log_pairs, similarity, links}` with the following features.

- **log_frequency** is the difference in log2 unigram counts, treating unseen words as −7 in log space.
- **association** is the change in summed adjacent association. Use min(16, log2(total × pair_count / (left_count × right_count))) for each observed link with known endpoints and zero otherwise.
- **log_pairs** is the change in the sum of log2(1 + pair_count) for those links.
- **similarity** is normalized character Levenshtein similarity after language-specific phonetic folding. It must lie in [0,1].
- **links** is the change in the number of observed neighboring links, from −2 to 2.

Compute changes as candidate minus original. Call `score(eligible)` and skip empty results. Never process protected tokens by default. The score uses weights 0.2, 0.4, 0.3, 1 and 1 in field order. Review only the best eligible alternative per source token. Calibrate a threshold on separate recordings. No dictionary, recognizer or trained model is bundled with the header.

## Evidence

In exploratory replay, a threshold strictly above 1.75 reduced 722 word edits to 709 across 4,494 reference words. Six recordings regressed and one previously exact transcript was broken. Development chose this policy by first minimum among eight variants. The test set has been repeatedly inspected. The CLI remains unchanged. Use the header for review only.
