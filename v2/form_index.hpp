#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace aff {
// One byte per normalized symbol. IDs refer to positions in the supplied list.
class FormIndex {
  using Id = std::uint32_t;
  using View = std::string_view;
  std::vector<Id> offsets, forward, reverse;
  std::string pool;

  View word(Id id) const noexcept {
    return View(pool).substr(offsets[id], offsets[id + 1] - offsets[id]);
  }
  template<bool Back>
  static unsigned char symbol(View s, std::size_t i) noexcept {
    return static_cast<unsigned char>(s[Back ? s.size() - i - 1 : i]);
  }
  template<bool Back>
  static int compare(View a, View b) noexcept {
    for (std::size_t i=0; i<std::min(a.size(), b.size()); ++i) {
      int d=int(symbol<Back>(a,i))-int(symbol<Back>(b,i));
      if (d) return d;
    }
    return int(a.size()>b.size())-int(a.size()<b.size());
  }
  static bool close(View a, View b) noexcept {
    if (a.size()>b.size()) std::swap(a,b);
    if (b.size()-a.size()>1) return false;
    std::size_t k=0;
    while (k<a.size() && a[k]==b[k]) ++k;
    return k==a.size() || a.substr(k+(a.size()==b.size()))==b.substr(k+1);
  }
  template<bool Back, class Emit>
  void range(View key, View anchor, std::size_t length, Emit& emit) const {
    const auto& ids=Back ? reverse : forward;
    auto it=std::lower_bound(ids.begin(),ids.end(),anchor,
      [&](Id id,View s){View t=word(id);
        return t.size()!=length ? t.size()<length : compare<Back>(t,s)<0;});
    for (;it!=ids.end();++it) {
      View t=word(*it);
      if (t.size()!=length || t.size()<anchor.size()) break;
      auto part=Back ? t.substr(t.size()-anchor.size()) : t.substr(0,anchor.size());
      if (part!=anchor) break;
      // A form matching both halves was already visited in the forward range.
      if (Back && t.substr(0,key.size()/2)==key.substr(0,key.size()/2)) continue;
      if (close(key,t)) emit(*it);
    }
  }
  template<bool Back, class Emit>
  void scan(View key, View anchor, Emit& emit) const {
    if (key.size()) range<Back>(key,anchor,key.size()-1,emit);
    range<Back>(key,anchor,key.size(),emit);
    if (key.size()<std::numeric_limits<Id>::max()) range<Back>(key,anchor,key.size()+1,emit);
  }
public:
  template<class Read>
  FormIndex(std::size_t count, Read read) {
    constexpr auto limit=std::numeric_limits<Id>::max();
    if (count>=limit) throw std::length_error("too many forms");
    offsets.reserve(count+1);
    offsets.push_back(0);
    for (std::size_t i=0;i<count;++i) {
      const auto& s=read(i);
      if (s.size()>limit-pool.size()) throw std::length_error("form pool too large");
      pool.append(s);
      offsets.push_back(static_cast<Id>(pool.size()));
    }
    pool.shrink_to_fit();
    forward.resize(count);
    std::iota(forward.begin(),forward.end(),Id{0});
    reverse=forward;
    std::sort(forward.begin(),forward.end(),
      [&](Id i,Id j){return word(i).size()!=word(j).size() ? word(i).size()<word(j).size() : compare<false>(word(i),word(j))<0;});
    std::sort(reverse.begin(),reverse.end(),
      [&](Id i,Id j){return word(i).size()!=word(j).size() ? word(i).size()<word(j).size() : compare<true>(word(i),word(j))<0;});
  }
  template<class Emit>
  void each(View key, Emit emit) const {
    // One edit leaves a whole half intact, including edits at the boundary.
    scan<false>(key,key.substr(0,key.size()/2),emit);
    if (key.size()>=2) scan<true>(key,key.substr(key.size()/2),emit);
  }
  std::size_t storage_bytes() const noexcept {
    return pool.capacity()+1+sizeof(Id)*(offsets.capacity()+forward.capacity()+reverse.capacity());
  }
};
} // namespace aff
