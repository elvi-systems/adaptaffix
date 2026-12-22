# Look up phrases across word boundaries

If speech recognition splits a word in the wrong place, searching each fragment separately can miss the intended word. This optional C++17 helper compares a joined input with the joined form of a word or phrase. Retain the original token boundaries separately for display and review.

## Try it

Save this example as example.cpp beside nearby.hpp and run `c++ -std=c++17 example.cpp && ./a.out`.

```cpp
#include "nearby.hpp"
#include <cstdio>
int main() {
    aff::Nearby<2> near;
    if (!near.reset("icecream")) return 1;
    near.offer(1, "icecream"); // host entry "ice cream"
    near.offer(2, "iscream");  // host entry "i scream"
    for (auto item : near)
        std::printf("%u %u\n", static_cast<unsigned>(item.id), item.score);
}
```

The first result is ID 1 with score 100. Similarity alone cannot tell whether the speaker meant the food or the action. Use surrounding words and preserve a way to reject every candidate.

## Integration

1. Supply normalized keys with exactly one byte per symbol. Use a stable mapping shared by input and dictionary. Passing Turkish UTF-8 directly would count some characters twice. Keep display strings outside the lookup.
2. Join one to three adjacent input tokens. Call reset on the key and skip it when reset returns false. Valid lengths are 2 through 28 symbols. An empty candidate is ignored.
3. Offer candidates in the order you want for ties. The helper retains up to K results, default 48 and maximum 256. Deduplicate IDs before offering them. The helper accepts repeated keys to represent different word boundaries. Reuse its storage on the next reset.
4. Pass selected phrases to the host for contextual ranking. Keep protected words and numbers intact. The optional [PhraseRank](rank.md) accepts 39 Q10 features. Five extra features can capture presence in this search, similarity divided by 100, reciprocal rank starting at one, deletion and insertion. Fit weights specifically for those features before using them.

## Cost and limits

The score is 200 times the longest common subsequence length divided by the combined key lengths. Reject values below 55 before rounding to the nearest integer. The maximum length difference is half the input length rounded down, clamped between 2 and 5. The implementation uses a 32-bit mask per symbol and allocates no heap buffer. A 48-result instance takes 1,416 bytes on the tested x86-64 build.

The caller supplies all dictionary storage and decides which entries to scan. A full scan can be expensive for an always-on device. Preselect by length and restrict searches to uncertain spans where practical. The demonstration does not include research lexicons, language models, or personal dictionaries. The existing CLI does not run this search automatically.
