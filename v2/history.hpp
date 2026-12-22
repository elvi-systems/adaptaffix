#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace aff {
// One source phrase per call. Zero target means "keep the original".
// Zero neighbor means an actual boundary, never a wildcard.
struct HistoryEvent {
  std::uint32_t recording, target, left, right;
};
enum class HistoryPolicy { Exact, Transfer };
struct HistorySuggestion {
  std::uint32_t target = 0;
  unsigned priority = 0;
};

inline HistorySuggestion suggest_history(
    const HistoryEvent* events, std::size_t count, std::uint32_t left,
    std::uint32_t right, bool eligible,
    HistoryPolicy policy = HistoryPolicy::Exact) {
  if (!eligible || !events || !count || count > 128) return {};
  struct Evidence { std::uint32_t recording; unsigned flags; };
  std::array<Evidence,128> seen{};
  unsigned used=0;
  std::uint32_t target=0;
  for (std::size_t i=0;i<count;++i) {
    const auto& e=events[i];
    if (!e.recording) return {};
    if (e.target) {
      if (target && target!=e.target) return {};
      target=e.target;
    }
    bool both=e.left==left && e.right==right;
    if (both && !e.target) return {};
    if (!(left && left==e.left) && !(right && right==e.right)) continue;
    unsigned j=0;
    while (j<used && seen[j].recording!=e.recording) ++j;
    if (j==used) seen[used++].recording=e.recording;
    seen[j].flags |= e.target ? (both ? 3u : 1u) : 4u;
  }
  unsigned exact=0, support=0, keep=0;
  for (unsigned i=0;i<used;++i) {
    support+=bool(seen[i].flags&1);
    exact+=bool(seen[i].flags&2);
    keep+=bool(seen[i].flags&4);
  }
  bool suggest=policy==HistoryPolicy::Transfer ?
      (exact>=2 || support>=keep+3) : (exact && !keep);
  if (!target || !suggest) return {};
  return {target, (exact?10u:0u)+(support>8?8u:support)};
}
} // namespace aff
