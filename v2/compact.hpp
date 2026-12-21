#pragma once
#include "engine.hpp"
namespace aff {
// A packed tail lexicon. Keep the original strings once, with a 32-bit
// offset and a 32-bit phonetic prefix. Always verify matches after lookup.
struct Tail {
  string pool;
  vector<U> idx;
  string key(string s) const {
    s = sound(latin(s));
    s.erase(unique(s.begin(), s.end()), s.end());
    return s;
  }
  static U prefix(const string &s) { return hashword(s) << 32; }
  void load(string path) {
    ifstream in(path + ".words");
    string w;
    unsigned count;
    U h;
    idx.reserve(80000);
    pool.reserve(900000);
    for (unsigned i = 0; i < 120000 && in >> w >> count >> h; i++) {
      if (i < Lexicon::N)
        continue;
      if (w.size() > 32 || !count || hashword(w) != h)
        throw runtime_error("invalid rare word");
      auto k = key(w);
      if (k.size() < 4)
        continue;
      idx.push_back(prefix(k) | pool.size());
      pool.push_back(char(w.size()));
      pool += w;
    }
    sort(idx.begin(), idx.end());
  }
  Words lookup(const string &s) const {
    Words out;
    if (idx.empty())
      return out;
    auto k = key(s);
    if (k.size() < 4)
      return out;
    auto p = prefix(k);
    auto it = lower_bound(idx.begin(), idx.end(), p);
    for (; it != idx.end() && (*it >> 32) == (p >> 32) && out.size() < 8;
         it++) {
      unsigned off = unsigned(*it);
      auto w = pool.substr(off + 1, pool[off]);
      if (key(w) == k)
        out.push_back(w);
    }
    return out;
  }
};
// A small directory into the sorted pair array bounds the hot bridge search.
struct PairDirectory {
  array<unsigned, 16385> offsets{};
  vector<pair<unsigned, U>> bridges;
  explicit PairDirectory(const Lexicon &lex) {
    for (U entry : lex.bi)
      offsets[1 + (entry >> 50)]++;
    for (size_t i = 1; i < offsets.size(); i++)
      offsets[i] += offsets[i - 1];
    for (unsigned i = 0; i < min(size_t(64), lex.words.size()); i++) {
      auto &w = lex.words[i].w;
      if (!protected_word(w) && !latin(w).empty())
        bridges.emplace_back(i, hashword(w));
    }
  }
  float lookup(const Lexicon &lex, U a, U b) const {
    U key = join(a, b) & ~U(255);
    unsigned j = key >> 50;
    for (unsigned i = offsets[j]; i < offsets[j + 1]; ++i) {
      U v = lex.bi[i];
      if (v >= key)
        return (v & ~U(255)) == key ? float(v & 255) / 8 : 0;
    }
    return 0;
  }
};
} // namespace aff
