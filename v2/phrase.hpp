#pragma once
#include "engine.hpp"
namespace aff {
struct PhraseIndex {
  struct Rule {
    string src, dest;
    unsigned count;
  };
  vector<Rule> rules;
  vector<U> slots;
  bool cautious = false;
  array<unsigned, 32769> offset{};
  string pool;
  static constexpr U mask = (1u << 24) - 1;
  static string flat(const Words &w) {
    string s;
    for (auto &t : w)
      s += latin(t);
    return s;
  }
  void insert(const string &surface, const string &key, unsigned freq) {
    if (key.size() < 3 || key.size() > 24 || surface.size() > 100)
      return;
    if (pool.size() + surface.size() + 2 > mask)
      throw runtime_error("phrase pool overflow");
    slots.push_back((hashword(key) << 24) | pool.size());
    pool.push_back(char(surface.size()));
    pool.push_back(char(min(255, int(log2(1. + freq) * 8))));
    pool += surface;
  }
  void load(const string &path) {
    ifstream words(path + ".words"), extra(path + ".phrases");
    if (!words || !extra)
      throw runtime_error("missing phrase pack");
    slots.reserve(152000);
    pool.reserve(2000000);
    string w, line;
    unsigned n;
    U h;
    for (unsigned i = 0; i < 120000 && words >> w >> n >> h; i++) {
      if (w.size() > 32 || hashword(w) != h || !n)
        throw runtime_error("invalid phrase word");
      if (!protected_word(w))
        insert(w, latin(w), n);
    }
    int phrases = 0;
    while (getline(extra, line)) {
      if (line.size() > 128)
        throw runtime_error("oversized phrase row");
      istringstream s(line);
      char op;
      if (!(s >> op >> n) || !n)
        throw runtime_error("bad phrase row");
      string tail;
      getline(s, tail);
      auto tokens = split(tail);
      if (op == 'P' && (tokens.size() == 2 || tokens.size() == 3) &&
          ++phrases <= 32000) {
        bool valid = true;
        string text;
        for (auto &t : tokens) {
          if (protected_word(t) || t.size() > 32 || latin(t).empty())
            valid = false;
          text += (text.empty() ? "" : " ") + t;
        }
        if (valid)
          insert(text, flat(tokens), n);
      } else if (op == 'E' && tokens.size() == 2 && rules.size() < 64) {
        auto src = latin(tokens[0]), dst = latin(tokens[1]);
        if ((src.empty() && tokens[0] != "-") ||
            (dst.empty() && tokens[1] != "-"))
          continue;
        if (src != dst && max(src.size(), dst.size()) <= 2)
          rules.push_back({src, dst, n});
      } else
        throw runtime_error("bad phrase entry");
    }
    sort(slots.begin(), slots.end());
    for (auto x : slots)
      offset[1 + (x >> 49)]++;
    for (size_t i = 1; i < offset.size(); i++)
      offset[i] += offset[i - 1];
  }
  template <class Add>
  void search(const Lexicon &lex, const Words &input, int i, Add add) const {
    if (slots.empty())
      return;
    string key;
    bool unknown = false;
    for (int j = i; j < min(int(input.size()), i + 3); ++j) {
      auto &w = input[j];
      auto x = latin(w);
      if (x.empty() || protected_word(w) || w.size() > 32)
        break;
      key += x;
      if (key.size() > 24)
        break;
      unknown |= !lex.freq(w);
      if (key.size() < 3)
        continue;
      auto probe = [&](const string &q, unsigned support) {
        U prefix = hashword(q) << 24;
        auto bucket = prefix >> 49;
        auto it = slots.begin() + offset[bucket];
        auto end = slots.begin() + offset[bucket + 1];
        while (it != end && *it < prefix)
          ++it;
        int count = 0;
        for (; it != end && (*it & ~mask) == prefix && count < 10;
             ++it, ++count) {
          unsigned start = *it & mask;
          auto out = split(pool.substr(start + 2, (unsigned char)pool[start]));
          if (flat(out) != q || equal(out.begin(), out.end(), input.begin() + i,
                                      input.begin() + j + 1))
            continue;
          if (out.size() == 1 && i == j && !unknown)
            continue;
          float freq = (unsigned char)pool[start + 1] / 8.f;
          float left = lex.pair(at(input, i - 1), out.front()) -
                       lex.pair(at(input, i - 1), input[i]);
          float right = lex.pair(out.back(), at(input, j + 1)) -
                        lex.pair(input[j], at(input, j + 1));
          float score =
              .24f * (left + right) + .1f * freq + (unknown ? 1.f : -2.f);
          score += support ? min(1.5f, .45f * support) - 2.f : 1.8f;
          if (cautious && !support && left + right <= 0)
            score -= 3;
          add(j - i + 1, out, score, support ? "channel" : "respacing");
        }
      };
      probe(key, 0);
      if (!unknown || key.size() < 4)
        continue;
      for (auto &rule : rules) {
        for (size_t at = 0; (at = key.find(rule.src, at)) != string::npos;
             ++at) {
          auto modified = key;
          modified.replace(at, rule.src.size(), rule.dest);
          probe(modified, rule.count);
        }
      }
    }
  }
};
} // namespace aff
