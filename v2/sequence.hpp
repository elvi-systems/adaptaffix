#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace aff {
// Each option consumes [position,end). Token IDs are positive.
// A deletion has first == last == 0. Its previous token survives.
struct SequenceArc {
  std::size_t end;
  std::uint32_t first, last;
  double local; // Include internal transitions and the edit penalty.
  bool copy;
};
enum class SequenceStatus { ok, capacity, invalid, no_path };

template<std::size_t Length, std::size_t Width>
struct SequenceSearch {
  static_assert(Length > 0 && Length < 65535 && Width > 0 && Width < 65535);
  struct Cell {
    double score;
    std::uint32_t last;
    std::uint16_t from, slot, option, edits;
  };
  std::array<std::array<Cell, Width>, Length+1> states;
  std::array<std::uint16_t, Length+1> used;
  struct Result {
    SequenceStatus status = SequenceStatus::invalid;
    double score = 0;
    std::uint16_t edits = 0;
    // One-based option at each consumed span's start, zero inside a span.
    std::array<std::uint16_t, Length> choice{};
  };

  template<class Count, class Get, class Link>
  Result solve(std::size_t n, Count count, Get get, Link link) {
    if (n > Length) return {SequenceStatus::capacity};
    used.fill(0);
    states[0][0] = {};
    used[0] = 1;
    auto better = [](const Cell& a, const Cell& b) {
      return a.score > b.score || (a.score == b.score && a.edits < b.edits);
    };
    for (std::size_t i=0; i<n; ++i) {
      const std::size_t size = count(i);
      if (size > 65535) return {SequenceStatus::capacity};
      for (std::size_t k=0; k<size; ++k) {
        const SequenceArc a = get(i,k);
        if (a.end <= i || a.end > n || (!a.first != !a.last) ||
            !std::isfinite(a.local) || (a.copy && !a.first))
          return {SequenceStatus::invalid};
        for (std::uint16_t j=0; j<used[i]; ++j) {
          const auto& prev = states[i][j];
          double score = prev.score + a.local;
          if (prev.last && a.first) score += link(prev.last,a.first);
          if (!std::isfinite(score)) return {SequenceStatus::invalid};
          Cell next{score, a.last ? a.last : prev.last, std::uint16_t(i), j,
                    std::uint16_t(k+1), std::uint16_t(prev.edits + !a.copy)};
          auto& row = states[a.end];
          auto& len = used[a.end];
          std::size_t p = 0;
          while (p<len && row[p].last != next.last) ++p;
          if (p == len) {
            if (len == Width) return {SequenceStatus::capacity};
            row[len++] = next;
          } else if (better(next,row[p])) row[p] = next;
        }
      }
    }
    if (!used[n]) return {SequenceStatus::no_path};
    Cell best = states[n][0];
    for (std::size_t j=1; j<Width && j<used[n]; ++j)
      if (better(states[n][j],best)) best=states[n][j];
    Result result{SequenceStatus::ok,best.score,best.edits};
    while (n) {
      n = best.from;
      result.choice[n] = best.option;
      best = states[n][best.slot];
    }
    return result;
  }
};
} // namespace aff
