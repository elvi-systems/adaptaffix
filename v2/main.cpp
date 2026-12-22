#include "agreement.hpp"
#include "journal.hpp"
#include <chrono>
#include <memory>
#include <random>
#include <sys/resource.h>
using namespace aff;
struct Model {
  array<float, D * F> fw;
  array<float, D> fb, head;
  float bias;
  array<float, H * D> emb;
  array<float, L * D> pos;
  array<float, D> q;
  array<float, D * D> key, val;
  array<float, D *(F + D)> mix;
  array<float, D> mb, output;
  float offset;
  template <class T> void read(ifstream &in, T &p) {
    in.read(reinterpret_cast<char *>(&p), sizeof p);
  }
  void load(const string &path) {
    ifstream in(path, ios::binary);
    char header[4];
    in.read(header, 4);
    if (!in || string(header, 4) != "AAF2")
      throw runtime_error("invalid weights");
    read(in, fw);
    read(in, fb);
    read(in, head);
    read(in, bias);
    read(in, emb);
    read(in, pos);
    read(in, q);
    read(in, key);
    read(in, val);
    read(in, mix);
    read(in, mb);
    read(in, output);
    read(in, offset);
    if (!in || in.peek() != EOF)
      throw runtime_error("wrong model size");
  }
  static float dot(const float *a, const float *b, int n) {
    float v = 0;
    for (int i = 0; i < n; i++)
      v += a[i] * b[i];
    return v;
  }
  float affix(const Candidate &c) const {
    float score = bias;
    for (int j = 0; j < D; j++)
      score +=
          max(0.f, fb[j] + dot(fw.data() + F * j, c.f.data(), F)) * head[j];
    return score;
  }
  float transformer(const Candidate &c) const {
    // Single-head attention. Only the pooling query needs an output.
    float t[L][D], a[L];
    for (int i = 0; i < L; i++) {
      float s = 0;
      for (int j = 0; j < D; j++)
        t[i][j] = emb[c.ids[i] * D + j] + pos[i * D + j];
      for (int j = 0; j < D; j++)
        s += q[j] * dot(t[i], key.data() + D * j, D);
      a[i] = s / 4;
    }
    float peak = *max_element(a, a + L), total = 0;
    for (float &x : a) {
      x = exp(x - peak);
      total += x;
    }
    float z[D] = {}, input[F + D];
    for (int i = 0; i < L; i++)
      for (int j = 0; j < D; j++)
        z[j] += a[i] * t[i][j] / total;
    copy(c.f.begin(), c.f.end(), input);
    for (int j = 0; j < D; j++)
      input[F + j] = q[j] + dot(z, val.data() + D * j, D);
    float score = offset;
    for (int j = 0; j < D; j++)
      score += max(0.f, mb[j] + dot(input, mix.data() + (F + D) * j, F + D)) *
               output[j];
    return score;
  }
};
struct Choice {
  string name;
  float ng, aa, tx, gate;
};
struct Runtime {
  Journal journal;
  Engine e;
  Model m{};
  unique_ptr<Spans> spans;
  size_t calls = 0, positions = 0, proposals = 0;
  Runtime(const string &base, string lang) : e(base, lang == "tr") {}
  Choice scores(const Candidate &c, int mode) {
    if (c.f[23])
      return {c.text, 100, 100, 100, 100};
    float aa = mode ? m.affix(c) : 0;
    bool use = mode == 2 || mode == 4 || (mode == 3 && abs(aa) < 2.5f);
    float tx = use ? m.transformer(c) : aa;
    calls += use;
    float prior = c.domain_delta;
    return {c.text, c.rank, aa + prior, tx + prior,
            (abs(aa) < 2.5f ? tx : aa) + prior};
  }
  Words spanRun(const Words &w, float cut, bool dump, bool guard,
                bool guardShort, bool terminal) {
    vector<vector<Arc>> graph(w.size());
    for (int i = 0; i < int(w.size()); i++) {
      auto &arcs = graph[i];
      arcs = spans->options(w, i);
      for (auto &c : e.propose(w, i)) {
        if (editable(c.text))
          arcs.push_back({i + 1, {c.text}, scores(c, 3).gate, "base"});
      }
      if (guardShort) {
        // A short fragment can be a legitimate article or suffix. Discount
        // the proposed split while retaining it for human review.
        for (auto &a : arcs) {
          if (a.reason != "seam" && a.end == i + 1 && a.out.size() > 1 &&
              any_of(a.out.begin(), a.out.end(),
                     [](const string &t) { return latin(t).size() <= 2; }))
            a.score -= 4;
        }
      }
      for (auto it = e.mem.entries.rbegin(); it != e.mem.entries.rend(); ++it)
        if (it->wrong == w[i] && it->left == at(w, i - 1) &&
            it->right == at(w, i + 1)) {
          arcs.clear();
          if (editable(w[i]) && editable(it->right_word) &&
              it->right_word != w[i])
            arcs.push_back({i + 1, {it->right_word}, 100, "confirmed"});
          for (int j = max(0, i - 2); j < i; ++j) {
            auto &prev = graph[j];
            prev.erase(remove_if(prev.begin(), prev.end(),
                                 [&](const Arc &a) { return a.end > i; }),
                       prev.end());
          }
          break;
        }
      positions += !arcs.empty();
      proposals += arcs.size();
    }
    if (guard)
      loops(w, graph, terminal);
    journal.apply(w, graph);
    if (dump) {
      for (size_t i = 0; i < w.size(); i++)
        for (auto &a : graph[i]) {
          cout << i << " " << a.end << " " << a.score << " " << a.reason;
          for (auto &t : a.out)
            cout << " " << t;
          cout << ";";
        }
      cout << "\n";
    }
    return decode(w, graph, cut);
  }
  Words run(const Words &w, int mode, float threshold, bool dump) {
    if (mode >= 5)
      return spanRun(w, threshold, dump, mode >= 6, mode == 14 || mode >= 16,
                     mode >= 16);
    Words result = w;
    for (int i = 0; i < int(w.size()); i++) {
      auto opts = e.propose(w, i);
      positions += !opts.empty();
      proposals += opts.size();
      float high = threshold;
      for (auto &c : opts) {
        auto s = scores(c, mode);
        float v = mode == 0   ? s.ng
                  : mode == 1 ? s.aa
                  : mode == 2 ? s.tx
                              : s.gate;
        if (dump)
          cout << i << ' ' << s.name << ' ' << s.ng << ' ' << s.aa << ' '
               << s.tx << ' ' << s.gate << ';';
        if (v > high) {
          high = v;
          result[i] = s.name;
        }
      }
    }
    if (dump)
      cout << '\n';
    return result;
  }
};
void sample(Engine &e, const Words &w, int i, mt19937 &rng) {
  if (i < 0 || i >= int(w.size()) || latin(w[i]).size() < 3)
    return;
  Words input = w;
  string truth = w[i];
  auto choices = e.propose(w, i);
  if (rng() % 100 < 54) {
    if (!choices.empty() && rng() % 2)
      input[i] = choices[rng() % choices.size()].text;
    else {
      // Inject a Unicode scalar deletion, substitution or insertion.
      vector<int> offsets;
      for (int j = 0; j < int(truth.size()); j++)
        if ((truth[j] & 192) != 128)
          offsets.push_back(j);
      int j = rng() % offsets.size();
      offsets.push_back(truth.size());
      auto op = rng() % 3;
      input[i].replace(offsets[j], op == 0 ? 0 : offsets[j + 1] - offsets[j],
                       op == 1 ? "" : string(1, 'a' + rng() % 26));
    }
    choices = e.propose(input, i);
  }
  for (auto &c : choices) {
    cout << (c.text == truth);
    for (auto v : c.f)
      cout << ' ' << v;
    for (auto id : c.ids)
      cout << ' ' << id;
    cout << '\n';
  }
}
int main(int argc, char **argv) try {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  cout.precision(9);
  if (argc == 2 && string(argv[1]) == "review") {
    review(cin, cout);
    return 0;
  }
  if (argc < 4)
    throw runtime_error("usage: aff2 PACK_BASE LANG "
                        "sample|dump|predict|bench|learn|confirm [WEIGHTS "
                        "MODE THRESHOLD [MEMORY]]");
  string op = argv[3], line;
  if (op == "confirm") {
    if (argc != 6 || !getline(cin, line))
      throw runtime_error(
          "confirm START LENGTH requires input and replacement lines");
    auto w = split(line);
    if (!getline(cin, line))
      throw runtime_error("missing replacement");
    auto num = [](const string &s) {
      if (s.empty() || s.find_first_not_of("0123456789") != string::npos)
        throw runtime_error("invalid range");
      return stoi(s);
    };
    int i = num(argv[4]), n = num(argv[5]);
    if (n < 1 || n > 4 || int(w.size()) - n < i)
      throw runtime_error("invalid phrase range");
    Journal::Item entry{{w.begin() + i, w.begin() + i + n},
                        split(line),
                        at(w, i - 1),
                        at(w, i + n)};
    entry.write(cout);
    return 0;
  }
  Runtime rt(argv[1], argv[2]);
  if (op == "sample") {
    mt19937 rng(719);
    while (getline(cin, line)) {
      auto w = split(line);
      if (w.size() < 3)
        continue;
      sample(rt.e, w, 1 + rng() % (w.size() - 2), rng);
    }
    return 0;
  }
  if (op == "learn") {
    if (argc != 7 || !getline(cin, line))
      throw runtime_error("learn MEMORY POSITION CORRECT_WORD");
    if (ifstream(argv[4]))
      rt.e.mem.load(argv[4]);
    rt.e.mem.learn(split(line), stoi(argv[5]), argv[6]);
    rt.e.mem.save(argv[4]);
    return 0;
  }
  if (argc < 7)
    throw runtime_error("need weights, mode, threshold");
  int mode = stoi(argv[5]);
  float cut = stof(argv[6]);
  if (mode < 0 ||
      (mode > 3 && mode != 5 && mode != 6 && mode != 7 && mode != 8 &&
       mode != 9 && mode != 14 && mode != 16 && mode != 18 && mode != 19 &&
       mode != 20) ||
      !isfinite(cut))
    throw runtime_error("bad mode/threshold");
  if ((mode == 18 || mode == 19) && op != "dump" && op != "bench")
    throw runtime_error("modes 18 and 19 are review only. Use dump or bench");
  if (mode >= 5)
    rt.spans = make_unique<Spans>(rt.e);
  if (mode >= 7)
    rt.spans->tail.load(argv[1]);
  if (mode >= 8)
    rt.spans->phrases.load(argv[1]);
  if (mode == 18)
    rt.spans->seams = true;
  if (mode == 9)
    rt.spans->phrases.cautious = true;
  if (mode)
    rt.m.load(argv[4]);
  if (mode == 19 || mode == 20) {
    rt.journal.transfer = mode == 19;
    if (argc != 8)
      throw runtime_error("a separate phrase journal is required");
    ifstream file(argv[7]);
    if (!file)
      throw runtime_error("cannot open phrase journal");
    rt.journal.load(file);
  } else if (argc == 8)
    rt.e.mem.load(argv[7]);
  if (op == "parity") {
    Candidate c{};
    float x, y;
    unsigned n = 0;
    while (cin >> c.f[0]) {
      for (int i = 1; i < F; i++)
        cin >> c.f[i];
      for (int &id : c.ids) {
        float v;
        if (!(cin >> v) || !isfinite(v) || v < 0 || v >= H)
          throw runtime_error("bad id");
        id = int(v);
      }
      if (!(cin >> x >> y) || fabs(rt.m.affix(c) - x) > 0.0002 ||
          fabs(rt.m.transformer(c) - y) > 0.0002)
        throw runtime_error("native output mismatch");
      ++n;
    }
    if (!n)
      throw runtime_error("no samples");
    cout << n << " rows matched" << endl;
    return 0;
  }
  vector<double> times;
  size_t count = 0;
  while (getline(cin, line)) {
    auto w = split(line);
    if (op == "bench") {
      for (int k = 0; k < 6; k++) {
        auto t = chrono::steady_clock::now();
        auto r = rt.run(w, mode, cut, false);
        double us =
            chrono::duration<double, micro>(chrono::steady_clock::now() - t)
                .count();
        if (k)
          times.push_back(us);
        for (auto &s : r)
          count += s.size();
      }
    } else if (op == "dump") {
      rt.run(w, mode >= 5 ? mode : 4, cut, true);
    } else if (op == "predict") {
      auto result = rt.run(w, mode, cut, false);
      for (size_t i = 0; i < result.size(); i++)
        cout << (i ? " " : "") << result[i];
      cout << '\n';
    } else
      throw runtime_error("unknown command");
  }
  if (op == "bench" && !times.empty()) {
    sort(times.begin(), times.end());
    rusage r{};
    getrusage(RUSAGE_SELF, &r);
    ifstream status("/proc/self/status");
    string line;
    while (getline(status, line))
      if (line.find("VmHWM:") == 0) {
        istringstream fields(line.substr(6));
        fields >> r.ru_maxrss;
      }
    cout << times[times.size() / 2] << ' ' << times[times.size() * 95 / 100]
         << ' ' << r.ru_maxrss << ' ' << rt.positions / 6 << ' '
         << rt.proposals / 6 << ' ' << rt.calls / 6 << ' ' << count << '\n';
  }
  return 0;
} catch (const exception &e) {
  cerr << e.what() << '\n';
  return 1;
}
