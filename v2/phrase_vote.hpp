#pragma once
#include <cmath>
#include <cstdint>
#include <optional>

namespace aff {
// Raw counts, not log frequencies. The caller verifies candidate eligibility
// and counts distinct alternative transcripts of the same utterance only.
struct PhraseVote {
  unsigned source_words, target_words, unknown_source, unknown_target;
  unsigned folded_distance, spelling_distance, votes, alternatives;
  std::uint64_t source, target, left_before, right_before, left_after, right_after;

  std::optional<double> score(bool eligible) const {
    if (!eligible || !votes || votes > alternatives || !target ||
        !source_words || source_words > 3 || !target_words || target_words > 3 ||
        source_words + target_words < 3 || unknown_source > source_words ||
        unknown_target > target_words || !spelling_distance ||
        folded_distance > 3 || spelling_distance > 5)
      return std::nullopt;
    auto count = [](std::uint64_t n) { return std::log2(1.0 + double(n)); };
    double gain = std::log2((1.0 + double(target)) / (1.0 + double(source))) +
                  6 * (double(target_words) - source_words) +
                  4 * (double(unknown_source) - unknown_target) -
                  2.0 * folded_distance - 2.0 * spelling_distance;
    double context = -(count(left_before) + count(right_before)) +
                      (count(left_after) + count(right_after));
    return gain + context + 3.0 * votes;
  }
};
} // namespace aff
