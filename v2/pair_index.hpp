#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <utility>
#include <cmath>
#include <limits>
namespace aff {
class PairIndex {
  static constexpr unsigned Bits=18;
  static constexpr std::uint32_t N=1u<<Bits;
  static constexpr unsigned Shift=64-Bits;
  static constexpr std::uint64_t Mask=(std::uint64_t{1}<<Shift)-1;
  std::vector<std::uint32_t> offsets;
  std::vector<std::uint64_t> entries;
  std::vector<float> values;
public:
  using Item=std::pair<std::uint64_t,float>;
  explicit PairIndex(std::vector<Item> rows) : offsets(N+1) {
    if(rows.size()>std::numeric_limits<std::uint32_t>::max())
      throw std::length_error("too many pairs");
    std::sort(rows.begin(),rows.end(),[](auto a, auto b){return a.first<b.first;});
    std::vector<float> tmp;
    tmp.reserve(rows.size());
    for (auto [key,v]:rows) {
      if(!std::isfinite(v)) throw std::invalid_argument("nonfinite weight");
      tmp.push_back(v);
      ++offsets[1+(key>>Shift)];
    }
    std::sort(tmp.begin(),tmp.end());
    values.assign(tmp.begin(),std::unique(tmp.begin(),tmp.end()));
    if(values.size()>N) throw std::length_error("too many distinct weights");
    for(unsigned i=1;i<=N;i++)offsets[i]+=offsets[i-1];
    entries.reserve(rows.size());
    std::uint64_t last=0;
    for(auto [key,v]:rows){
      if(!entries.empty() && last==key) throw std::invalid_argument("duplicate pair key");
      last=key;
      const auto rank=std::lower_bound(values.begin(),values.end(),v)-values.begin();
      entries.push_back((key&Mask)|(std::uint64_t(rank)<<Shift));
    }
  }
  float get(std::uint64_t key,float fallback=0) const noexcept {
    if(offsets.empty())return fallback;
    auto p=key>>Shift;
    for(auto i=offsets[p];i<offsets[p+1];++i){
      auto x=entries[i];
      if((x&Mask)==(key&Mask))return values[x>>Shift];
    }
    return fallback;
  }
  std::size_t bytes()const noexcept{
    return offsets.capacity()*sizeof(offsets[0])+entries.capacity()*sizeof(entries[0])+values.capacity()*sizeof(values[0]);
  }
};
}
