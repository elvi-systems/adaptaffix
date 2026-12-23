# Look up similar word forms

Use this optional C++17 header when a recognizer may have confused one symbol in a word. It returns every dictionary row within one insertion, deletion or substitution, including exact matches. It never edits the transcript.

## Example

```cpp
#include "form_index.hpp"
#include <iostream>
int main() {
  std::vector<std::string> words{"yarin", "yakin", "yaz"};
  aff::FormIndex index(words.size(), [&](std::size_t i) {
    return std::string_view(words[i]);
  });
  index.each("yakin", [&](std::uint32_t id) {
    std::cout << words[id] << '\n';
  });
}
```

Compile with `c++ -std=c++17 -O2 example.cpp`. The two matches are `yarin` and `yakin`. The caller can keep original spellings in a separate array, rank by surrounding words, and keep the original if unsure.

## Encoding

Distance counts bytes. Choose a consistent mapping from normalized symbols to bytes for both dictionary and query. For Turkish, lowercase with the correct I/İ mapping first. Assign a single byte per letter, including ı, ğ, ç, ö, ş and ü. Plain UTF-8 counts multibyte characters as several edits. Intentional sound folding may create collisions. Distinct IDs that share a spelling are returned separately. Embedded zero bytes work with explicit string lengths.

## API and limits

The constructor copies results of the reader into a byte pool. Return a string or string view valid through the copy. Keep row IDs stable. Input count must be less than UINT32_MAX and the combined byte length at most UINT32_MAX. Prefer constructing once off the hot path. The two ID arrays are sorted by length then forward and reverse spelling. The builder uses extra temporary capacity. The final vectors require approximately 12 bytes per entry plus the spelling bytes. `storage_bytes()` reports retained buffer capacities including the string terminator. It excludes allocator overhead and the caller's external data.

Queries visit lengths n−1, n and n+1. One edit preserves either the prefix half or suffix half. The second search skips rows already covered by the first. A final distance check rejects unrelated forms. Empty keys and single-symbol keys can scan many entries. Common short anchors can be expensive, so the host should control query length and total workload. Each ID is emitted once. Order has no ranking meaning. The lookup itself allocates no result list. The callback controls its own memory. Concurrent reads are safe when the index is unchanged and callbacks use separate state.

## Verification

Run `make test` in v2 or compile `form_index_test.cpp` directly. The exhaustive test compares to a separate dynamic programming implementation over every string through length five on a three-byte alphabet plus a duplicate key.
