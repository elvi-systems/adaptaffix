#pragma once
#include <algorithm>
#include <cstdint>
#include <string_view>

namespace aff {
// One byte per normalized symbol. Callers retain the phrase dictionary.
// Pass dictionary entries in preferred tie order. No temporary string copies.
template <unsigned K = 48> class Nearby {
  static_assert(K > 0 && K <= 256, "invalid result capacity");
  std::uint32_t mask[256]{};
  unsigned length = 0, count = 0;
  static unsigned bits(std::uint32_t x) {
    x -= (x >> 1) & 0x55555555U;
    x = (x & 0x33333333U) + ((x >> 2) & 0x33333333U);
    return (((x + (x >> 4)) & 0x0f0f0f0fU) * 0x01010101U) >> 24;
  }

public:
  struct Match {
    std::uint32_t id;
    unsigned score;
  };

private:
  Match best[K]{};

public:
  bool reset(std::string_view query) {
    length = count = 0;
    if (query.size() < 2 || query.size() > 28)
      return false;
    std::fill_n(mask, 256, 0U);
    for (unsigned char ch : query)
      mask[ch] |= std::uint32_t(1) << length++;
    return true;
  }
  void offer(std::uint32_t id, std::string_view text) {
    if (!length || text.empty())
      return;
    unsigned limit = std::clamp(length / 2, 2U, 5U);
    if (text.size() + limit < length || text.size() > length + limit)
      return;
    unsigned total = length + unsigned(text.size());
    if (count == K &&
        (200 * std::min(length, unsigned(text.size())) + total / 2) / total <=
            best[K - 1].score)
      return;
    std::uint32_t state = 0;
    for (unsigned char ch : text) {
      auto x = mask[ch] | state;
      state = x & ~(x - ((state << 1) | 1U));
    }
    unsigned num = 200 * bits(state);
    if (num < 55 * total)
      return;
    unsigned score = (num + total / 2) / total;
    if (count == K && score <= best[K - 1].score)
      return;
    if (count < K)
      ++count;
    unsigned j = count - 1;
    while (j && best[j - 1].score < score) {
      best[j] = best[j - 1];
      --j;
    }
    best[j] = {id, score};
  }
  const Match *begin() const { return best; }
  const Match *end() const { return best + count; }
};
} // namespace aff
