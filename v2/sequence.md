# Joint sequence review

Two edits may sound unlikely on their own yet form a familiar pair together. The optional C++17 header [sequence.hpp](sequence.hpp) scores whole paths through host-supplied edits. The CLI still uses its existing policies. This header includes no vocabulary or recognition model.

## Example

The tokens 1 and 2 represent the current words. Each replacement costs two points. Only the combination of 3 followed by 4 earns six points.

```cpp
#include "sequence.hpp"
#include <cassert>
int main() {
  aff::SequenceArc options[2][2] = {
    {{1,1,1,0,true}, {1,3,3,-2,false}},
    {{2,2,2,0,true}, {2,4,4,-2,false}}
  };
  aff::SequenceSearch<2,2> search;
  auto r = search.solve(2, [](auto){return 2;},
    [&](auto i,auto k){return options[i][k];},
    [](auto a,auto b){return a==3 && b==4 ? 6.0 : 0.0;});
  assert(r.status == aff::SequenceStatus::ok);
  assert(r.score == 2 && r.edits == 2);
  assert(r.choice[0] == 2 && r.choice[1] == 2);
}
```

## Host contract

* Supply one unchanged path, including a copy option at every position. Reject protected edits before search. Keep the source unless a user accepts the review. Do not perform external actions from suggestions.
* Each arc consumes at least one input token and ends at an exclusive position. Store the full output phrase separately. Attach insertions to an adjacent token. Set first and last to positive output IDs, or both to zero for deletion. Deletions preserve the previous token for the next link.
* Local scores include all internal phrase links and any edit penalties. The callback adds only the transition between neighboring nonempty outputs. No boundary scores are added. Supply deterministic finite scores. The search retains the best prefix per last token and position. Ties favor fewer edited arcs.
* Results use one-based option numbers at each start and zero inside a consumed span. On capacity exhaustion, invalid input or no path, discard the result and keep the original. Width bounds distinct last IDs at a position, including paths through deletions. There is no silent pruning. Use one workspace per concurrent call.
* The search allocates no heap memory. On the test x86-64 compiler the 64-position, 16-state workspace occupied 25,096 bytes excluding callbacks, graph and result. Place it outside a small thread stack. The host owns candidate retrieval and memory for its language model.

## Checks and limits

Compile and run `g++ -O2 -std=c++17 sequence_test.cpp -o sequence_test && ./sequence_test`. The test compares scores and reconstructed paths against exhaustive search on 500 small generated graphs. It also covers empty and malformed input, ties, capacity and deletions.

On an exploratory replay of 216 archived speech hypotheses, the host's selected threshold removed two of 709 word errors across 4,494 reference words. Both came from one Turkish example. Independent scoring produced the same result. No multiple-edit path was selected at this setting. The 6,000 synthetic examples retained 3,102 errors without personal history. These figures do not establish a general improvement from joint search. The host dictionaries, recordings and experimental scoring policy are outside this release.
