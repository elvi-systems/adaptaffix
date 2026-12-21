// Streaming corpus builder. Input is grouped by language, source<TAB>text.
#include <bits/stdc++.h>
using namespace std;
using U = uint64_t;
U hashword(string_view w) {
  U h = 14695981039346656037ull;
  for (unsigned char c : w)
    h = (h ^ c) * 1099511628211ull;
  return h;
}
U join(U x, U y) {
  return ((x * 0x9e3779b185ebca87ULL) ^ y) * 0xc6a4a7935bd1e995ULL;
}
struct Slot {
  U key;
  unsigned count;
};
struct Word {
  string s;
  unsigned count;
};
struct Corpus {
  string base;
  bool tr;
  unordered_map<U, Word> lex;
  unordered_map<U, vector<string>> block;
  vector<Slot> pairs = vector<Slot>(1 << 24);
  unsigned prune = 3;
  size_t lines = 0, total = 0, excluded = 0;
  Corpus(string name, bool tr) : base(name), tr(tr) {
    ifstream file(base + ".exclude");
    if (!file)
      throw runtime_error("missing exclusion list");
    string line;
    while (getline(file, line)) {
      stringstream ss(line);
      string w, u, v;
      if (!(ss >> w >> u >> v))
        throw runtime_error("short exclusion");
      block[join(join(hashword(w), hashword(u)), hashword(v))].push_back(
          " " + line + " ");
    }
  }
  void feed(string_view line) {
    ++lines;
    string norm;
    norm.reserve(line.size() + 2);
    norm += ' ';
    for (size_t j = 0; j < line.size(); ++j) {
      unsigned char c = line[j];
      if (c < 128) {
        if (c == 'I' && tr)
          norm += "ı";
        else if (c >= 'A' && c <= 'Z')
          norm += char(c + 32);
        else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
          norm += c;
        else if (norm.back() != ' ')
          norm += ' ';
      } else if (c >= 192 && c < 224 && j + 1 < line.size()) {
        int t = (c & 31) * 64 + (line[++j] & 63);
        if (t == 304)
          norm += 'i';
        else if (t >= 192 && t <= 383) {
          if ((t <= 222 && t != 215) || t == 286 || t == 350)
            t += t < 256 ? 32 : 1;
          norm += char(192 | (t >> 6));
          norm += char(128 | (t & 63));
        } else if (norm.back() != ' ')
          norm += ' ';
      } else if (norm.back() != ' ')
        norm += ' ';
    }
    if (norm.back() != ' ')
      norm += ' ';
    struct Token {
      U key;
      string_view w;
    };
    static thread_local vector<Token> words;
    words.clear();
    for (size_t i = 1; i < norm.size();) {
      size_t end = norm.find(' ', i);
      string_view w(norm.data() + i, end - i);
      i = end + 1;
      U k = hashword(w);
      if (words.size() >= 2) {
        auto it = block.find(
            join(join(words[words.size() - 2].key, words.back().key), k));
        if (it != block.end())
          for (auto &q : it->second)
            if (norm.find(q) != string::npos) {
              excluded++;
              return;
            }
      }
      words.push_back({k, w});
    }
    U prev = 0;
    for (auto [k, w] : words) {
      if (w.size() > 32) {
        prev = 0;
        continue;
      }
      auto &item = lex[k];
      if (!item.count++)
        item.s = w;
      ++total;
      if (prev) {
        U id = join(prev, k);
        auto &slot = pairs[(id ^ (id >> 32)) & (pairs.size() - 1)];
        if (slot.key == id)
          slot.count++;
        else if (!slot.count)
          slot = {id, 1};
        else
          slot.count--;
      }
      prev = k;
    }
    if (lex.size() > 2400000) {
      for (auto it = lex.begin(); it != lex.end();)
        if (it->second.count <= prune)
          it = lex.erase(it);
        else
          ++it;
      ++prune;
    }
  }
  void save() {
    vector<pair<unsigned, U>> order;
    for (auto &[k, w] : lex)
      order.emplace_back(w.count, k);
    sort(order.rbegin(), order.rend());
    order.resize(min(order.size(), size_t(120000)));
    ofstream f(base + ".words");
    for (auto [n, k] : order)
      f << lex.at(k).s << ' ' << n << ' ' << k << '\n';
    order.clear();
    for (auto &s : pairs)
      if (s.count >= 10)
        order.emplace_back(s.count, s.key);
    if (order.size() > 600000) {
      nth_element(order.begin(), order.begin() + 600000, order.end(),
                  greater<>());
      order.resize(600000);
    }
    sort(order.rbegin(), order.rend());
    ofstream g(base + ".bigrams");
    for (auto [n, k] : order)
      g << k << ' ' << n << '\n';
    f.close();
    g.close();
    if (!g || !f)
      throw runtime_error("write failed");
    cerr << base << " lines " << lines << " tokens " << total << " excluded "
         << excluded << endl;
  }
};
int main(int argc, char **argv) {
  if (argc != 2)
    return 2;
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  string line, lang;
  unique_ptr<Corpus> c;
  size_t bytes = 0, other = 0;
  while (getline(cin, line)) {
    bytes += line.size() + 1;
    if (line.size() < 4 || line[2] != '\t') {
      other++;
      continue;
    }
    string l = line.substr(0, 2);
    if (l != "en" && l != "tr" && l != "es") {
      other++;
      continue;
    }
    if (l != lang) {
      if (c) {
        c->save();
        c.reset();
      }
      lang = l;
      c = make_unique<Corpus>(string(argv[1]) + "/" + l, l == "tr");
    }
    c->feed(string_view(line).substr(3));
    if (c->lines % 2000000 == 0)
      cerr << l << " " << c->lines << " " << c->lex.size() << endl;
  }
  if (c)
    c->save();
  cerr << "bytes " << bytes << " other " << other << endl;
}
