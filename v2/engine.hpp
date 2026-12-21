#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
using namespace std;
namespace aff {
using U = uint64_t;
using Words = vector<string>;
inline U hashword(string_view w) {
  U h = 14695981039346656037ull;
  for (unsigned char c : w)
    h = (h ^ c) * 1099511628211ull;
  return h;
}
inline U join(U x, U y) {
  return ((x * 0x9e3779b185ebca87ULL) ^ y) * 0xc6a4a7935bd1e995ULL;
}
inline Words split(const string &s) {
  istringstream in(s);
  Words w;
  string x;
  while (in >> x)
    w.push_back(x);
  return w;
}
inline string at(const Words &w, int i) {
  return i < 0 ? "<" : i >= int(w.size()) ? ">" : w[i];
}
inline string latin(string_view x) {
  string r;
  for (size_t i = 0; i < x.size(); i++) {
    unsigned char c = x[i];
    if (c >= 'a' && c <= 'z')
      r += c;
    else if (c >= 192 && c < 224 && i + 1 < x.size()) {
      int t = ((c & 31) << 6) | (x[++i] & 63);
      switch (t) {
      case 305:
        r += 'I';
        break;
      case 287:
        r += 'G';
        break;
      case 351:
        r += 'S';
        break;
      case 231:
        r += 'C';
        break;
      case 246:
        r += 'O';
        break;
      case 252:
        r += 'U';
        break;
      case 241:
        r += 'N';
        break;
      case 224:
      case 225:
      case 226:
      case 228:
        r += 'a';
        break;
      case 232:
      case 233:
      case 234:
        r += 'e';
        break;
      case 237:
      case 238:
        r += 'i';
        break;
      case 243:
      case 244:
        r += 'o';
        break;
      case 250:
        r += 'u';
        break;
      default:
        return {};
      }
    } else
      return {};
  }
  return r;
}
inline string sound(string s) {
  for (char &c : s)
    switch (c) {
    case 'I':
    case 'y':
      c = 'i';
      break;
    case 'G':
    case 'k':
    case 'q':
      c = 'g';
      break;
    case 'S':
    case 'z':
      c = 's';
      break;
    case 'C':
    case 'j':
      c = 'c';
      break;
    case 'O':
      c = 'o';
      break;
    case 'U':
      c = 'u';
      break;
    case 'N':
      c = 'n';
      break;
    case 'p':
      c = 'b';
      break;
    case 't':
      c = 'd';
      break;
    case 'f':
      c = 'v';
      break;
    }
  return s;
}
inline int suffix(const string &s) {
  static constexpr string_view endings[] = {
      "larIndan", "lerinden", "larIna", "lerine", "larIn", "lerin", "yordu",
      "acak",     "ecek",     "iyor",   "Iyor",   "uyor",  "Uyor",  "dan",
      "den",      "tan",      "ten",    "lar",    "ler",   "mIS",   "miS",
      "muS",      "mUS",      "mak",    "mek",    "da",    "de",    "ta",
      "te",       "la",       "le",     "In",     "in",    "un",    "Un",
      "Im",       "im",       "um",     "Um",     "ma",    "me",    "dI",
      "di",       "du",       "dU"};
  for (auto e : endings)
    if (s.size() >= e.size() + 3 &&
        s.compare(s.size() - e.size(), e.size(), e) == 0)
      return int(e.size());
  return 0;
}
inline int distance2(string_view a, string_view b) {
  if (a.size() > 32 || b.size() > 32 || abs(int(a.size()) - int(b.size())) > 2)
    return 3;
  // Only the mismatched middle contributes to Levenshtein distance.
  while (!a.empty() && !b.empty() && a.front() == b.front()) {
    a.remove_prefix(1);
    b.remove_prefix(1);
  }
  while (!a.empty() && !b.empty() && a.back() == b.back()) {
    a.remove_suffix(1);
    b.remove_suffix(1);
  }
  if (a.empty() || b.empty())
    return int(a.size() + b.size());
  int d[33];
  for (int j = 0; j <= int(b.size()); j++)
    d[j] = j;
  for (int i = 1; i <= int(a.size()); i++) {
    int diag = d[0];
    d[0] = i;
    for (int j = 1; j <= int(b.size()); j++) {
      int old = d[j];
      d[j] = min({old + 1, d[j - 1] + 1, diag + (a[i - 1] != b[j - 1])});
      diag = old;
    }
  }
  return d[b.size()];
}
inline bool protected_word(const string &s) {
  static const set<string> keep = {
      "değil",  "yok",    "hayır", "asla",  "sil",   "silme", "etme",
      "kaydet", "kaybet", "alma",  "dur",   "iptal", "not",   "no",
      "never",  "don't",  "nunca", "jamás", "sin"};
  return keep.count(s);
}
// The high bits select a small contiguous range in each sorted index.
// Preserve lower_bound semantics even when signatures collide.
struct Buckets {
  vector<unsigned> starts;
  void build(const vector<U> &items) {
    starts.assign(16385, 0);
    for (U v : items)
      starts[1 + (v >> 50)]++;
    for (size_t i = 1; i < starts.size(); i++)
      starts[i] += starts[i - 1];
  }
  auto first(const vector<U> &items, U key) const {
    unsigned j = key >> 50;
    auto it = items.begin() + starts[j], end = items.begin() + starts[j + 1];
    if (end - it > 48)
      return lower_bound(it, end, key);
    while (it != end && *it < key)
      ++it;
    return it;
  }
};
struct Lexicon {
  static constexpr size_t N = 40000, B = 200000;
  struct Word {
    string w;
    float freq;
  };
  vector<Word> words;
  static_assert(N <= UINT16_MAX);
  vector<uint16_t> table = vector<uint16_t>(1 << 17, 0);
  vector<U> bi, index;
  Buckets pairs, signatures;
  static U signature(string_view s) { return hashword(s) << 16; }
  explicit Lexicon(const string &base) {
    ifstream a(base + ".words"), b(base + ".bigrams");
    if (!a || !b)
      throw runtime_error("missing lexicon files");
    string w;
    U h;
    unsigned count;
    while (words.size() < N && a >> w >> count >> h) {
      if (w.size() > 32 || !count || h != hashword(w))
        throw runtime_error("invalid word row");
      auto pos = h & (table.size() - 1);
      while (table[pos])
        pos = (pos + 1) & (table.size() - 1);
      words.push_back({w, float(log2(1. + count))});
      table[pos] = words.size();
    }
    while (bi.size() < B && b >> h >> count)
      bi.push_back((h & ~U(255)) | min(255, int(round(log2(1. + count) * 8))));
    sort(bi.begin(), bi.end());
    index.reserve(words.size() * 9);
    for (size_t i = 0; i < words.size(); i++) {
      auto x = latin(words[i].w);
      if (x.size() < 2 || x.size() > 22)
        continue;
      index.push_back(signature(x) | i);
      index.push_back(signature(":" + sound(x)) | i);
      if (x.size() > 2)
        for (size_t j = 0; j < x.size(); j++)
          index.push_back(signature(x.substr(0, j) + x.substr(j + 1)) | i);
    }
    sort(index.begin(), index.end());
    pairs.build(bi);
    signatures.build(index);
  }
  float freq(const string &s) const {
    auto pos = hashword(s) & (table.size() - 1);
    while (table[pos]) {
      auto &x = words[table[pos] - 1];
      if (x.w == s)
        return x.freq;
      pos = (pos + 1) & (table.size() - 1);
    }
    return 0;
  }
  float pair(const string &a, const string &b) const {
    return pairHash(hashword(a), hashword(b));
  }
  float pairHash(U a, U b) const {
    auto key = join(a, b) & ~U(255);
    auto it = pairs.first(bi, key);
    return it == bi.end() || (*it & ~U(255)) != key ? 0 : float(*it & 255) / 8;
  }
  Words find(const string &x) const {
    vector<unsigned> ids;
    auto scan = [&](const string &s) {
      U key = signature(s);
      auto it = signatures.first(index, key);
      for (int j = 0; it != index.end() && (*it & ~U(65535)) == key && j < 36;
           ++j, ++it)
        ids.push_back(*it & 65535);
    };
    scan(x);
    scan(":" + sound(x));
    for (size_t j = 0; j < x.size(); ++j)
      scan(x.substr(0, j) + x.substr(j + 1));
    sort(ids.begin(), ids.end());
    ids.erase(unique(ids.begin(), ids.end()), ids.end());
    Words result;
    for (auto id : ids)
      result.push_back(words[id].w);
    return result;
  }
};
struct Memory {
  // Only explicit confirmations update the bounded local journal.
  struct Entry {
    string wrong, left, right, right_word;
  };
  vector<Entry> entries;
  void learn(const Words &w, int i, const string &correct) {
    if (i < 0 || i >= int(w.size()) || correct.size() > 32 ||
        latin(correct).empty() || w[i].size() > 32 ||
        at(w, i - 1).size() > 32 || at(w, i + 1).size() > 32)
      throw runtime_error("invalid correction");
    entries.push_back({w[i], at(w, i - 1), at(w, i + 1), correct});
    if (entries.size() > 128)
      entries.erase(entries.begin());
  }
  void save(const string &file) const {
    ofstream f(file);
    for (auto &e : entries)
      f << e.wrong << ' ' << e.left << ' ' << e.right << ' ' << e.right_word
        << '\n';
    f.close();
    if (!f)
      throw runtime_error("memory write failed");
  }
  void load(const string &file) {
    ifstream f(file);
    if (!f)
      throw runtime_error("memory read failed");
    Entry e;
    while (f >> e.wrong >> e.left >> e.right >> e.right_word) {
      if (entries.size() >= 128 || e.wrong.size() > 32 || e.left.size() > 32 ||
          e.right.size() > 32 || e.right_word.size() > 32 ||
          latin(e.right_word).empty())
        throw runtime_error("bad memory");
      entries.push_back(e);
    }
  }
};
constexpr int F = 24, D = 16, L = 7, H = 2048;
struct Candidate {
  string text;
  float rank;
  float domain_delta;
  array<float, F> f;
  array<int, L> ids;
};
inline int token(const string &w) { return hashword(w) % H; }
struct Engine {
  Lexicon lex;
  Memory mem;
  bool tr;
  map<pair<string, char>, vector<pair<string, int>>> domain;
  Engine(const string &base, bool tr) : lex(base), tr(tr) {
    ifstream in(base + ".domain");
    string a, b;
    char side;
    int n;
    int count = 0;
    while (in >> a >> side >> b >> n) {
      if (++count > 98304 || n < 1 || a.size() > 128 || b.size() > 128)
        throw runtime_error("bad domain data");
      domain[{a, side}].push_back({b, n});
    }
  }
  vector<Candidate> propose(const Words &w, int i) {
    auto &s = w[i];
    auto x = latin(s);
    if (x.size() < (domain.empty() ? 3 : 2) || x.size() > 22 ||
        protected_word(s))
      return {};
    auto l = at(w, i - 1), r = at(w, i + 1);
    string learned;
    map<string, int> personal;
    for (auto &e : mem.entries) {

      if (e.wrong == s && e.left == l && e.right == r)
        learned = e.right_word;
      personal[e.right_word]++;
    }
    if (learned == s || (personal.count(s) && learned.empty()))
      return {};
    float a = lex.freq(s), b = lex.pair(l, s), c = lex.pair(s, r);
    map<string, float> evidence;
    if (!domain.empty()) {
      for (auto key : {make_pair(l, 'r'), make_pair(r, 'l')}) {
        auto found = domain.find(key);
        if (found == domain.end())
          continue;
        for (auto &p : found->second)
          evidence[p.first] += log2(1.f + p.second);
      }
    }
    if (learned.empty() && evidence.empty() &&
        ((b && c) || (a > 18 && (b || c))))
      return {};
    auto pool = lex.find(x);
    for (auto &item : evidence)
      pool.push_back(item.first);
    float prior = evidence.empty() ? 0 : evidence[s];
    int sx = tr ? suffix(x) : 0;
    if (sx && x.size() - sx >= 4 && !a) {
      auto base = x.substr(0, x.size() - sx);
      size_t p = s.size();
      for (int n = 0; n < sx; n++) {
        --p;
        while (p > 0 && ((unsigned char)s[p] & 192) == 128)
          --p;
      }
      // Back off to a known base with the same last vowel class.
      auto vowel = [](const string &z) {
        for (auto j = z.rbegin(); j != z.rend(); j++) {
          if (string_view("aIou").find(*j) != string_view::npos)
            return 1;
          if (string_view("eiOU").find(*j) != string_view::npos)
            return 2;
        }
        return 0;
      };
      for (auto &stem : lex.find(base))
        if (vowel(latin(stem)) == vowel(base))
          pool.push_back(stem + s.substr(p));
    }
    for (auto &[t, n] : personal)
      if (n >= 2 || t == learned)
        pool.push_back(t);
    sort(pool.begin(), pool.end());
    pool.erase(unique(pool.begin(), pool.end()), pool.end());
    vector<Candidate> best;
    auto ph = sound(x);
    for (auto &t : pool) {
      if (t == s || protected_word(t))
        continue;
      auto y = latin(t);
      if (y.empty() || y.size() > 24 || t.size() > 32)
        continue;
      auto py = sound(y);
      int dist = distance2(x, y);
      bool confirmed = t == learned;
      float ev = evidence.count(t) ? evidence.at(t) : 0;
      if (!confirmed && dist > (ev > 0 ? 2 : 1) && ph != py)
        continue;
      float u = lex.freq(t), v = lex.pair(l, t), z = lex.pair(t, r);
      bool known = personal.count(t);
      if (!confirmed && !known && !ev && !v && !z && a > 0)
        continue;
      int sy = tr ? suffix(y) : 0;
      float tail =
          sx && sx == sy && x.substr(x.size() - sx) == y.substr(y.size() - sy);
      float stem = tr && (sx || sy) &&
                   x.substr(0, x.size() - sx) == y.substr(0, y.size() - sy);
      float rank = (u - a) * .16f + (v + z - b - c) * .55f - 1.3f * dist +
                   1.5f * (ph == py) + .4f * tail + .25f * stem + known +
                   100 * confirmed;
      float delta = ev - prior;
      rank += delta;
      array<float, F> f = {a / 20,
                           u / 20,
                           b / 16,
                           c / 16,
                           v / 16,
                           z / 16,
                           (u - a) / 16,
                           (v - b) / 16,
                           (z - c) / 16,
                           float(a == 0),
                           float(b || c),
                           float(v && z),
                           float(ph == py),
                           float(x.front() == y.front()),
                           float(x.back() == y.back()),
                           float(x.size() == y.size()),
                           float(dist) / 2,
                           tail,
                           stem,
                           float(sx != 0),
                           float(sy != 0),
                           float(x.size()) / 16,
                           float(known),
                           float(confirmed)};
      best.push_back({t,
                      rank,
                      delta,
                      f,
                      {token(at(w, i - 2)), token(l), token(s), token(t),
                       token(r), token(at(w, i + 2)),
                       token(y.substr(y.size() - min(size_t(3), y.size())))}});
    }
    sort(best.begin(), best.end(), [](auto &a, auto &b) {
      return a.rank > b.rank || (a.rank == b.rank && a.text < b.text);
    });
    if (best.size() > 4)
      best.resize(4);
    return best;
  }
};
} // namespace aff
