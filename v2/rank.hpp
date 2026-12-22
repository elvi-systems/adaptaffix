#pragma once
#include <cstddef>
#include <cstdint>

namespace aff {
// Signed Q10 inputs. Column zero in weights is the intercept.
// Features and weights belong to the host. No training or transcript storage.
template <unsigned D> struct LinearRank {
  static_assert(D == 34 || D == 39, "supported feature count");
  static constexpr unsigned dims = D;
  using Features = std::int16_t[dims];
  std::int16_t weights[dims + 1]{};
  std::int64_t score(const Features &features) const noexcept {
    std::int64_t s = std::int64_t(weights[0]) * 1024;
    for (unsigned k = 0; k < dims; k++)
      s += std::int64_t(weights[k + 1]) * features[k];
    return s;
  }
};

using RankModel = LinearRank<34>;
using PhraseRank = LinearRank<39>;

// Process starts in descending order. Each row may be empty.
// ids are supplied by the host. Zero is reserved for keeping the input.
template <std::size_t N> class ReviewPath {
  static_assert(N > 0 && N <= 65535, "unsupported input capacity");
  std::int64_t value[N + 1]{};
  std::uint32_t ids[N]{};
  std::uint16_t ends[N]{};
  std::size_t n = 0, row = 0;
  bool ready = false;

public:
  bool reset(std::size_t words) noexcept {
    ready = words <= N;
    if (!ready)
      return false;
    n = row = words;
    value[n] = 0;
    return true;
  }
  bool begin(std::size_t start) noexcept {
    if (!ready || !row || start != row - 1)
      return false;
    row = start;
    ids[row] = 0;
    ends[row] = std::uint16_t(row + 1);
    value[row] = value[row + 1];
    return true;
  }
  template <unsigned D>
  bool offer(std::size_t end, std::uint32_t id, const LinearRank<D> &model,
             const typename LinearRank<D>::Features &x,
             std::int16_t threshold) noexcept {
    if (!ready || row == n || end <= row || end > n || !id)
      return false;
    const auto candidate =
        model.score(x) - std::int64_t(threshold) * 1024 + value[end];
    if (candidate > value[row]) {
      value[row] = candidate;
      ids[row] = id;
      ends[row] = std::uint16_t(end);
    }
    return true;
  }
  template <typename Emit> bool suggestions(Emit emit) const {
    if (!ready || row)
      return false;
    for (std::size_t i = 0; i < n; i = ends[i])
      if (ids[i])
        emit(i, ends[i], ids[i]);
    return true;
  }
};
} // namespace aff
