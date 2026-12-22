#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

namespace aff {
// Compare L A B R with L AB R. Counts must come from one language pack.
// The caller supplies a verified concatenation and an explicit protection flag.
struct JoinCounts {
  std::uint64_t total, left, a, b, joined, right;
  std::uint64_t left_a, a_b, b_right, left_joined, joined_right;

  std::optional<double> score(bool eligible) const {
    if (!eligible || !total || !joined || a_b ||
        std::max({left, a, b, joined, right}) > total ||
        left_a > std::min(left, a) || b_right > std::min(b, right) ||
        left_joined > std::min(left, joined) ||
        joined_right > std::min(joined, right))
      return std::nullopt;
    const double norm = std::log2(double(total));
    auto token = [norm](std::uint64_t f) {
      return f ? std::log2(double(f)) - norm : -norm - 7;
    };
    auto link = [norm](double x, double y, double xy) {
      if (!x || !y || !xy)
        return 0.0;
      return std::min(16.0, norm + std::log2(xy / (x * y)));
    };
    const double before = link(left, a, left_a) + link(b, right, b_right);
    const double after = link(left, joined, left_joined) +
                         link(joined, right, joined_right);
    return (token(joined) - (token(a) + token(b))) + (after - before);
  }
};
} // namespace aff
