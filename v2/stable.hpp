#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace aff {
// Caller-owned scratch. Word IDs must use the same vocabulary on both sides.
struct StableAlignment {
  static constexpr std::size_t cap = 96;
  using Row = std::array<std::uint8_t, cap+1>;
  std::array<Row,cap+1> prefix;
  Row suffix, next;

  template<class Emit>
  bool substitutions(const std::uint32_t* a, std::size_t n,
                     const std::uint32_t* b, std::size_t m, Emit emit) {
    if (n>cap || m>cap || (!a && n) || (!b && m)) return false;
    for (std::size_t j=0;j<=m;++j) prefix[0][j]=j;
    for (std::size_t i=1;i<=n;++i) {
      prefix[i][0]=i;
      for (std::size_t j=1;j<=m;++j)
        prefix[i][j]=std::min({prefix[i-1][j]+1, prefix[i][j-1]+1,
                              prefix[i-1][j-1]+(a[i-1]!=b[j-1])});
    }
    const int best=prefix[n][m];
    for (std::size_t j=0;j<=m;++j) suffix[j]=m-j;
    for (std::size_t i=n;i-- > 0;) {
      // Every path crosses this source row by one deletion or diagonal.
      // Count feasible crossings, never paths (their count may overflow).
      unsigned choices=0;
      std::size_t dest=m;
      next[m]=n-i;
      if (prefix[i][m]+1+suffix[m]==best) ++choices;
      for (std::size_t j=m;j-- > 0;) {
        int diag=suffix[j+1]+(a[i]!=b[j]);
        int drop=1+suffix[j];
        next[j]=std::min({diag,drop,1+next[j+1]});
        if (prefix[i][j]+drop==best) ++choices;
        if (prefix[i][j]+diag==best) { ++choices; dest=j; }
      }
      if (choices==1 && dest<m && a[i]!=b[dest]) emit(i,dest);
      std::copy_n(next.begin(),m+1,suffix.begin());
    }
    return true;
  }
};

struct StableDelta {
  double log_frequency, association, log_pairs, similarity;
  int links;
  std::optional<double> score(bool editable) const {
    if (!editable || !std::isfinite(log_frequency) || !std::isfinite(association) ||
        !std::isfinite(log_pairs) || !(similarity>=0 && similarity<=1) ||
        links < -2 || links > 2) return std::nullopt;
    double s=.2*log_frequency+.4*association+.3*log_pairs+links+similarity;
    if (!std::isfinite(s)) return std::nullopt;
    return s;
  }
};
} // namespace aff
