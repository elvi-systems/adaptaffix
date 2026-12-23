# Protect trusted words during final review

Use this C++17 header after the main editor has handled repeated phrases and spacing. A host can veto a last pass suggestion that would overwrite a name or a word the user chose to keep. The default command line stays unchanged.

## Example

```cpp
#include "trusted.hpp"
#include <cassert>
#include <sstream>
struct Edit {
  int end;
  std::vector<std::string> out;
};
int main() {
  aff::TrustedForms profile;
  std::istringstream selected("erkan\n");
  profile.load(selected);
  std::vector<std::string> input{"erkan", "geldi"};
  std::vector<std::vector<Edit>> graph(input.size());
  graph[0].push_back({1, {"erken"}});
  profile.filter(input, graph);
  assert(graph[0].empty());
}
```

Compile with `c++ -std=c++17 example.cpp`. Each graph row holds edits starting at that token. The end index is exclusive. Keep a copy fallback when decoding. The filter removes an edit if its output loses any trusted input word or changes the order of trusted words. Repeated words require repeated matches. A matching output may contain other words. Membership compares bytes exactly. Normalize the vocabulary and input consistently before calling. The filter cannot restore an earlier change.

## Scope and limits

Use one explicitly selected vocabulary per user and language. Load one normalized token per line with LF endings. Empty lines are skipped. At most 4,096 nonempty lines are accepted before deduplication, with 32 bytes per word. Spaces, ASCII control bytes and DEL are rejected. Validate UTF-8 in the host. Loading replaces previous entries only after successful parsing. An empty stream clears the vocabulary. No file is written by this class.

Use only trusted user input. Automatic transcripts can reinforce errors if added blindly. Make removal easy and never log vocabulary entries to analytics. Rebuild a separate instance before switching profiles. Concurrent queries must not race with loading.

Use this only for final suggestions. Applying a broad vocabulary before repetition cleanup can preserve entire erroneous loops. A trusted word can also occur in a genuine recognition mistake. Keep a review path for user overrides. The filter never creates a correction and does not check its meaning.

Run `make test` in v2 for malformed profiles, duplicate words, ordering, repeated tokens, overlapping spans and vocabulary replacement.
