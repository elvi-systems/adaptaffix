# Review two words that might belong together

Use the optional C++17 header when an upstream recognizer sometimes inserts a space inside a word. The host owns the language pack and thresholds. The scorer uses no text buffers or dynamic allocations.

## Prepare the counts

Consider a window L A B R. AB must be the exact concatenation of A and B in normalized UTF-8. Only offer it when both inputs and their joined form pass your language and protection policy. Reject names, numbers, commands and negations your policy must preserve. Never join across a sentence or speaker boundary.

Supply counts from one language, in this order.

| Members | Meaning |
|---|---|
| total | Sum of word counts in the retained dictionary |
| left, a, b, joined, right | Counts for L, A, B, AB and R |
| left_a, a_b, b_right | Counts for the original adjacent pairs |
| left_joined, joined_right | Counts for the proposed pairs |

Missing entries and sentence edges use zero. Zero can also mean a pair fell below your storage cutoff. A missing pair alone is weak evidence. Positive a_b, a missing joined entry, inconsistent counts or a false eligibility flag produce no suggestion.

## Example

```cpp
#include "join.hpp"
#include <cassert>
int main() {
    aff::JoinCounts counts{1024, 0, 16, 8, 4, 0, 0, 0, 0, 0, 0};
    auto score = counts.score(true);
    assert(score && *score == 5.0);
    counts.a_b = 1;
    assert(!counts.score(true));
}
```

Run `c++ -O2 -std=c++17 join_test.cpp -o join_test && ./join_test` to check the header.

## Interpret the score

For a known word the token term is log2(count / total). An unknown word receives −log2(total) − 7. Each observed pair adds log2(total × pair count / product of individual counts), capped above at 16. The result is the difference between the proposed and original sums. It is not a probability.

Use held-out recordings to calibrate the decision. Our exploratory threshold of 4.5 is specific to one retained dictionary. Resolve overlaps by maximizing the sum of scores minus the cutoff for disjoint edits. Leave the text unchanged on ties. Present edits for review. This header does not change the bundled CLI.
