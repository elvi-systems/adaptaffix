#pragma once
#include "spans.hpp"
#include <tuple>

namespace aff {
// Separate evidence producers must be identified by the host. A repeated
// candidate from one producer gets exactly one vote.
using Proposal = tuple<int, int, Words>;
struct Support {
  map<int, double> by_source;
  double score() const {
    double sum = 2.0 * (int(by_source.size()) - 2);
    for (auto &entry : by_source)
      sum += clamp(entry.second, -3., 3.);
    return sum;
  }
};
inline void review(istream &in, ostream &out) {
  string line;
  while (getline(in, line)) {
    if (line.size() > 16384)
      throw runtime_error("review input too long");
    auto h = split(line);
    if (h.empty() || h.size() > 256)
      throw runtime_error("expected 1 to 256 original words");
    map<Proposal, Support> pool;
    int count = 0;
    while (true) {
      if (!getline(in, line))
        throw runtime_error("missing review terminator");
      if (line == ".")
        break;
      if (++count > 4096 || line.size() > 1024)
        throw runtime_error("review limit exceeded");
      int src, i, j;
      double s;
      istringstream row(line);
      if (!(row >> src >> i >> j >> s) || !isfinite(s) || src < 0 || src > 15 ||
          i < 0 || i >= j || j > int(h.size()) || j - i > 8)
        throw runtime_error("invalid review proposal");
      if (row.peek() != char_traits<char>::eof() && row.peek() != ' ' &&
          row.peek() != '\t')
        throw runtime_error("invalid review score");
      string tail;
      getline(row, tail);
      Words w = split(tail);
      if (w.size() > 8)
        throw runtime_error("replacement too long");
      if (!all_of(h.begin() + i, h.begin() + j, editable) ||
          !all_of(w.begin(), w.end(), editable) ||
          equal(w.begin(), w.end(), h.begin() + i, h.begin() + j))
        continue;
      auto &votes = pool[Proposal{i, j, w}].by_source;
      auto pair = votes.emplace(src, s);
      if (!pair.second)
        pair.first->second = max(pair.first->second, s);
    }
    // Return non-overlapping suggestions. Ties favor retaining the input.
    vector<double> best(h.size() + 1);
    vector<decltype(pool.cbegin())> choice(h.size(), pool.cend());
    auto it = pool.crbegin();
    for (int i = int(h.size()) - 1; i >= 0; --i) {
      best[i] = best[i + 1];
      while (it != pool.crend() && get<0>(it->first) == i) {
        if (it->second.by_source.size() >= 2) {
          double value = best[get<1>(it->first)] + it->second.score() - 1.5;
          if (value > best[i]) {
            best[i] = value;
            choice[i] = prev(it.base());
          }
        }
        ++it;
      }
    }
    for (size_t i = 0; i < h.size();) {
      auto p = choice[i];
      if (p == pool.cend()) {
        ++i;
        continue;
      }
      auto &[begin, end, words] = p->first;
      out << begin << ' ' << end << ' ' << p->second.score() << ' '
          << p->second.by_source.size();
      for (auto &w : words)
        out << ' ' << w;
      out << '\n';
      i = end;
    }
    out << ".\n" << flush;
  }
}
} // namespace aff
