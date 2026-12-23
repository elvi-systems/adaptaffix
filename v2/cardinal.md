# Number spelling review

Optional C++17 helper. Preserve the original transcript and offer a display suggestion only for a known cardinal. No CLI defaults change.

```cpp
#include "cardinal.hpp"
#include <vector>
#include <string>
#include <cassert>
int main() {
    using Words = std::vector<std::string>;
    Words transcript{"tam","21","gün"};
    Words other{"tam","yirmi","bir","gün"};
    auto form = aff::review_cardinal(transcript, 1, other, aff::CardinalLanguage::Turkish);
    assert(form.count == 2 && form.words[0] == "yirmi" && form.words[1] == "bir");
}
```

Use another decoding of the same utterance. Require the same start index, adjacent tokens or boundaries, and a unique match in that alternative. Reject adjacent digit tokens and isolated numbers. A zero count means abstain. The caller must check source ambiguity and the original punctuation before tokenization. Never apply automatically to dates, amounts, measurements, medication, addresses or identifiers.

The lower-level `aff::spell_cardinal` accepts canonical ASCII integers 0 through 9999. Output holds up to eight views into static strings. English omits hyphens and “and”. Spanish uses standalone masculine forms without agreement. Turkish does not attach suffixes. This operation cannot recover a wrong numeric value.

Run `g++ -std=c++17 -O2 cardinal_test.cpp -o check && ./check` to verify all three vocabularies and rejection cases.
