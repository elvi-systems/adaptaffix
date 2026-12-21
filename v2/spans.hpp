#pragma once
#include "compact.hpp"
#include "phrase.hpp"
namespace aff {
// Normalized Turkish graphemes. Preserve vowel distinctions except ı/i,
// model soft g as lengthening, and collapse common voicing alternations.
inline string trkey(const string &text) {
  string key;
  for (char c : latin(text)) {
    if (c == 'G')
      continue;
    if (c == 'I')
      c = 'i';
    if (c == 'b')
      c = 'p';
    if (c == 'd')
      c = 't';
    if (c == 'g')
      c = 'k';
    if (c == 'c')
      c = 'C';
    if (key.empty() || key.back() != c)
      key += c;
  }
  return key;
}
inline bool editable(const string &x) {
  return !protected_word(x) && x.size() <= 32 && !latin(x).empty();
}
struct Arc {
  int end;
  Words out;
  float score;
  string reason;
};
struct Spans {
  Engine &e;
  vector<U> phon;
  bool seams = false;
  Tail tail;
  PhraseIndex phrases;
  PairDirectory directory;
  explicit Spans(Engine &engine) : e(engine), directory(engine.lex) {
    if (e.tr) {
      for (size_t j = 0; j < e.lex.words.size(); ++j)
        phon.push_back(Lexicon::signature(trkey(e.lex.words[j].w)) | j);
      sort(phon.begin(), phon.end());
    }
  }
  vector<Arc> options(const Words &w, int i) const {
    vector<Arc> arcs;
    auto a = w[i], l = at(w, i - 1), r = at(w, i + 1);
    if (!editable(a))
      return arcs;
    auto &lex = e.lex;
    float f = lex.freq(a), before = lex.pair(l, a), after = lex.pair(a, r);
    auto add = [&](int len, Words out, float score, string reason) {
      for (auto &x : out)
        if (!editable(x))
          return;
      arcs.push_back({i + len, out, score, reason});
    };
    // Confirmations with one shared neighbour are useful even in a new phrase.
    map<string, int> votes;
    for (auto &m : e.mem.entries) {
      if (m.right_word == a)
        return {};
      if (m.wrong == a) {
        if (m.left == l && m.right == r)
          continue;
        if ((m.left == l && i) || (m.right == r && i + 1 < int(w.size())))
          votes[m.right_word]++;
      }
    }
    phrases.search(lex, w, i, add);
    if (votes.size() == 1 && votes.begin()->second >= 2)
      add(1, {votes.begin()->first}, 6, "personal");
    if (!f) {
      auto rare = tail.lookup(a);
      if (find(rare.begin(), rare.end(), a) == rare.end())
        for (auto &b : rare) {
          float support = lex.pair(l, b) + lex.pair(b, r);
          bool accent = latin(a) == latin(b);
          add(1, {b},
              (accent && rare.size() == 1 ? 3.5f : 0.f) + .32f * support -
                  distance2(latin(a), latin(b)),
              "rare");
        }
    }
    if (e.tr && a.size() > 2) {
      auto key = Lexicon::signature(trkey(a));
      auto j = lower_bound(phon.begin(), phon.end(), key);
      for (int k = 0; j != phon.end() && (*j & ~U(65535)) == key && k < 12;
           ++j, ++k) {
        auto b = lex.words[*j & 65535].w;
        if (b != a && trkey(b) == trkey(a))
          add(1, {b},
              .35f * (lex.pair(l, b) + lex.pair(b, r) - before - after) +
                  .16f * (lex.freq(b) - f) - 2,
              "phon");
      }
    }
    if (!f)
      for (size_t j = 1; j < a.size(); ++j) {
        if ((a[j] & 192) == 128)
          continue;
        auto x = a.substr(0, j), y = a.substr(j);
        if (lex.freq(x) && lex.freq(y))
          add(1, {x, y},
              .35f * lex.pair(x, y) + .18f * (lex.pair(l, x) + lex.pair(y, r)) -
                  2,
              "split");
      }
    // Recover missing spaces with dictionary words and local pair evidence.
    // Preserve rare intact tokens and require support at the new boundary.
    if (seams && !f && a.size() >= 5) {
      auto rare = tail.lookup(a);
      if (find(rare.begin(), rare.end(), a) == rare.end()) {
        auto offer = [&](const Words &parts) {
          float evidence = 0;
          for (size_t j = 1; j < parts.size(); j++) {
            float p = lex.pair(parts[j - 1], parts[j]);
            if (!p)
              return;
            evidence += p;
          }
          float flank = lex.pair(l, parts.front()) + lex.pair(parts.back(), r);
          bool shortPart = any_of(parts.begin(), parts.end(),
                                  [](auto &x) { return latin(x).size() <= 2; });
          if (shortPart && !flank)
            return;
          float score =
              1.1f + .30f * evidence / (parts.size() - 1) + .25f * flank;
          add(1, parts, score, "seam");
        };
        for (size_t j = 1; j < a.size(); j++) {
          if ((a[j] & 192) == 128)
            continue;
          auto x = a.substr(0, j);
          if (!lex.freq(x))
            continue;
          auto y = a.substr(j);
          if (lex.freq(y))
            offer({x, y});
          for (size_t k = 1; k < y.size(); k++) {
            if ((y[k] & 192) == 128)
              continue;
            auto m = y.substr(0, k);
            if (!lex.freq(m) || !lex.pair(x, m))
              continue;
            auto z = y.substr(k);
            if (lex.freq(z))
              offer({x, m, z});
          }
        }
      }
    }
    if (!editable(r))
      return arcs;
    auto joined = a + r;
    if (lex.freq(joined))
      add(2, {joined},
          .24f * lex.freq(joined) +
              .3f * (lex.pair(l, joined) + lex.pair(joined, at(w, i + 2)) -
                     after) -
              2,
          "join");
    if (!f || !lex.freq(r)) {
      for (size_t j = 1; j < joined.size(); ++j) {
        if (j == a.size() || (joined[j] & 192) == 128)
          continue;
        auto x = joined.substr(0, j), y = joined.substr(j);
        if (lex.freq(x) && lex.freq(y) && lex.pair(x, y))
          add(2, {x, y},
              .32f * lex.pair(x, y) +
                  .22f * (lex.pair(l, x) + lex.pair(y, at(w, i + 2))) - 2,
              "boundary");
      }
    }
    if (!after && f && lex.freq(r)) {
      vector<pair<float, string>> bridge;
      U left = hashword(a), right = hashword(r);
      for (auto [j, h] : directory.bridges) {
        float p = directory.lookup(lex, left, h);
        if (!p)
          continue;
        float q = directory.lookup(lex, h, right);
        if (!q)
          continue;
        auto &b = lex.words[j];
        if (b.w != a && b.w != r)
          bridge.emplace_back(.28f * (p + q) - .23f * b.freq - 3, b.w);
      }
      sort(bridge.rbegin(), bridge.rend());
      for (size_t j = 0; j < min(size_t(3), bridge.size()); j++)
        add(1, {a, bridge[j].second}, bridge[j].first, "missing");
    }
    return arcs;
  }
};
// Optional decoder-loop guard. Preserve short or low-diversity repetitions.
inline void loops(const Words &w, vector<vector<Arc>> &g,
                  bool terminal = false) {
  if (w.size() < 30)
    return;
  for (size_t i = 0; i < w.size(); ++i) {
    for (size_t width = 4; width <= 32 && i + width * 5 <= w.size(); ++width) {
      size_t j = i + width;
      while (j + width <= w.size() &&
             equal(w.begin() + i, w.begin() + i + width, w.begin() + j))
        j += width;
      if (j - i < 5 * width || j - i - width < 24)
        continue;
      set<string> unique(w.begin() + i, w.begin() + i + width);
      if (unique.size() < 4)
        continue;
      // Only consume a partial cycle at the very end. A new continuation
      // after a shared prefix is evidence against cutting that prefix.
      size_t tail = w.size() - j;
      if (terminal && tail >= 4 && tail < width && 2 * tail >= width &&
          equal(w.begin() + j, w.end(), w.begin() + i))
        j = w.size();
      if (any_of(g.begin() + i, g.begin() + j, [](auto &row) {
            return any_of(row.begin(), row.end(),
                          [](auto &arc) { return arc.reason == "confirmed"; });
          }))
        continue;
      g[i].push_back(
          {int(j), Words(w.begin() + i, w.begin() + i + width), 101, "loop"});
      i = j - 1;
      break;
    }
  }
}
inline Words decode(const Words &w, const vector<vector<Arc>> &graph,
                    float cut) {
  vector<float> best(w.size() + 1);
  vector<int> take(w.size(), -1);
  for (int i = int(w.size()) - 1; i >= 0; --i) {
    best[i] = best[i + 1];
    for (size_t k = 0; k < graph[i].size(); k++) {
      const auto &a = graph[i][k];
      float gain = a.score - cut + best[a.end];
      if (gain > best[i]) {
        best[i] = gain;
        take[i] = int(k);
      }
    }
  }
  Words out;
  for (size_t i = 0; i < w.size();) {
    if (take[i] < 0)
      out.push_back(w[i++]);
    else {
      auto &arc = graph[i][take[i]];
      out.insert(out.end(), arc.out.begin(), arc.out.end());
      i = arc.end;
    }
  }
  return out;
}
} // namespace aff
