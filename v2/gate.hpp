#pragma once
#include <cmath>
#include <cstdint>
#include <optional>

namespace aff {
// Feed each distinct candidate once, in preferred tie order.
class ReviewGate {
  double best_ = 0, runner_ = 0;
  std::uint32_t id_ = 0;
  bool any_ = false;

public:
  bool offer(std::uint32_t id, double score) {
    if (!std::isfinite(score))
      return false;
    if (!any_ || score > best_) {
      if (any_ && best_ > 0)
        runner_ = best_;
      best_ = score;
      id_ = id;
      any_ = true;
    } else if (score > runner_) {
      runner_ = score;
    }
    return true;
  }
  struct Choice {
    std::uint32_t id;
    double score;
  };
  std::optional<Choice> choose(std::optional<double> cutoff) const {
    if (!cutoff || !std::isfinite(*cutoff) || !any_)
      return std::nullopt;
    double s = best_ - 0.5 * runner_;
    if (s < *cutoff)
      return std::nullopt;
    return Choice{id_, s};
  }
};
} // namespace aff
