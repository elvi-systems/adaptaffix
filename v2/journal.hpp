#pragma once
#include "spans.hpp"
namespace aff {
// Each line is one user decision. Replaying a line cannot increase support.
struct Journal {
  bool transfer = false;
  struct Item {
    Words source, target;
    string left, right;
    bool valid() const {
      auto ok = [](const Words &w) {
        return !w.empty() && w.size() <= 4 &&
               all_of(w.begin(), w.end(), editable);
      };
      auto context = [](const string &s) {
        return s.size() <= 32 && !latin(s).empty();
      };
      return ok(source) && ok(target) && (left == "<" || context(left)) &&
             (right == ">" || context(right));
    }
    void write(ostream &o) const {
      if (!valid())
        throw runtime_error("invalid phrase decision");
      o << left << ' ' << right << ' ' << source.size();
      for (auto &w : source)
        o << ' ' << w;
      for (auto &w : target)
        o << ' ' << w;
      o << '\n';
    }
  };
  map<Words, map<pair<string, string>, Words>> items;
  void load(istream &in) {
    string line;
    size_t count = 0;
    while (getline(in, line)) {
      if (++count > 128 || line.size() > 350)
        throw runtime_error("phrase journal limit");
      auto t = split(line);
      if (t.size() < 5 || t[2].size() != 1 || t[2][0] < '1' || t[2][0] > '4')
        throw runtime_error("invalid phrase header");
      size_t end = 3 + t[2][0] - '0';
      if (end >= t.size())
        throw runtime_error("missing phrase target");
      Item a{{t.begin() + 3, t.begin() + end},
             {t.begin() + end, t.end()},
             t[0],
             t[1]};
      if (!a.valid())
        throw runtime_error("invalid phrase decision");
      items[a.source][{a.left, a.right}] = a.target;
    }
    if (!in.eof() || in.bad())
      throw runtime_error("phrase read failed");
  }
  void apply(const Words &w, vector<vector<Arc>> &g) const {
    if (items.empty())
      return;
    struct Match {
      int start, end;
      Words out;
      bool exact;
    };
    vector<Match> matches;
    vector<int> cover(w.size());
    for (int i = 0; i < int(w.size()); i++) {
      Words key;
      for (int j = i; j < int(w.size()) && j < i + 4 && editable(w[j]); j++) {
        key.push_back(w[j]);
        auto found = items.find(key);
        if (found == items.end())
          continue;
        auto &contexts = found->second;
        auto l = at(w, i - 1), r = at(w, j + 1);
        auto exact = contexts.find({l, r});
        Words out;
        if (exact != contexts.end())
          out = exact->second;
        else {
          if (!transfer)
            continue;
          // Generalize only with two distinct matching contexts on one side.
          // Any competing target, including an explicit veto, blocks transfer.
          auto &first = contexts.begin()->second;
          if (first == key || contexts.size() < 2)
            continue;
          int left = 0, right = 0;
          bool conflict = false;
          for (auto &[pair, target] : contexts) {
            if (target != first) {
              conflict = true;
              break;
            }
            left += i > 0 && pair.first == l;
            right += j + 1 < int(w.size()) && pair.second == r;
          }
          if (conflict || max(left, right) < 2)
            continue;
          out = first;
        }
        // A boundary sentinel is too weak to disambiguate short function
        // words. Only a veto is allowed without two real neighbors here.
        if (key != out && key.size() == 1 && out.size() == 1 &&
            min(latin(key.front()).size(), latin(out.front()).size()) <= 2 &&
            (!i || j + 1 == int(w.size()) || exact == contexts.end()))
          continue;
        matches.push_back({i, j + 1, out, exact != contexts.end()});
        for (int p = i; p <= j; p++)
          cover[p]++;
      }
    }
    if (matches.empty())
      return;
    // Protect the entire range from older spans and loop trimming.
    for (size_t i = 0; i < g.size(); i++) {
      auto &row = g[i];
      row.erase(remove_if(row.begin(), row.end(),
                          [&](const Arc &a) {
                            return any_of(cover.begin() + i,
                                          cover.begin() + a.end,
                                          [](int n) { return n > 0; });
                          }),
                row.end());
    }
    for (auto &m : matches) {
      if (any_of(cover.begin() + m.start, cover.begin() + m.end,
                 [](int n) { return n > 1; }))
        continue;
      if (equal(m.out.begin(), m.out.end(), w.begin() + m.start,
                w.begin() + m.end))
        continue;
      g[m.start].push_back({m.end, m.out, m.exact ? 100.f : 6.f,
                            m.exact ? "confirmed" : "transfer"});
    }
  }
};
} // namespace aff
