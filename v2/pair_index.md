# Compact pair lookup

Use [pair_index.hpp](pair_index.hpp) for a large, read-only table of transition weights. The optional C++17 class is independent of the CLI. Supply your own stable 64-bit pair identifiers and finite float weights.

```cpp
#include "pair_index.hpp"
#include <cassert>
int main() {
  aff::PairIndex weights({{123, 1.5f}, {987, 2.0f}});
  auto pair = [](unsigned a, unsigned b) {
    return (std::uint64_t(a) << 32) | b;
  };
  assert(weights.get(pair(0,123)) == 1.5f);
  assert(weights.get(456, -1.0f) == -1.0f);
}
```

For a large table pass a vector of `aff::PairIndex::Item` by move to the constructor. Build outside the audio thread. The constructor sorts the rows and uses temporary storage. Lookup allocates nothing. Pass a read-only lookup callback to [sequence review](sequence.md) if you use positive token IDs.

The top 18 bits of a key select a bucket. Each 64-bit entry stores the other 46 bits and an index into the distinct float values. The original key is checked exactly. Callers are responsible for collisions in their own key generation. The example's packed IDs illustrate encoding only. If most high bits are equal, lookup scans long buckets. Distribute keys across high bits for performance.

* Duplicate keys and nonfinite weights throw `std::invalid_argument`.
* More than 262,144 distinct numerical weights or more than 4,294,967,295 rows throw `std::length_error`.
* The offset array alone takes just over 1 MiB. Favor simpler storage for small dictionaries. The `bytes()` method returns allocated vector capacity in bytes and excludes temporary buffers, the object itself and allocator overhead.

Compile the checks with `g++ -std=c++17 -O2 pair_index_test.cpp -o check && ./check`. They cover bucket boundaries, repeated weights, absent keys, invalid input and 100,000 random keys.

In a desktop host with 600,000 pairs per language, retained index storage was 5.62–5.65 MiB. A host optimization also packed candidate IDs and similarity into one 32-bit value. Together they reduced median Turkish shortlist and decoding time from 6.56 to 2.05 ms across three paired runs. This includes neither speech recognition nor initial retrieval. The comparison does not isolate the contribution of each change. The public header implements only the pair table. No phone or power results are implied.
