#include "nearby.hpp"
#include "rank.hpp"
#include <cassert>
#include <random>
#include <string>
#include <vector>
using namespace std;
int main() {
  aff::Nearby<4> q;
  assert(!q.reset("a") && !q.reset(string(29, 'a')));
  assert(q.reset("bugun"));
  q.offer(1, "bugun");
  q.offer(2, "bugun");
  assert(q.end() - q.begin() == 2 && q.begin()[0].id == 1 &&
         q.begin()[1].score == 100);
  mt19937 rng(34);
  for (unsigned n = 2; n <= 28; ++n) {
    string a(n, 'a');
    for (char &c : a)
      c = char(128 + rng() % 3);
    assert(q.reset(a));
    vector<pair<int, unsigned>> wanted;
    for (unsigned k = 0; k < 200; k++) {
      string b(1 + rng() % 34, 'b');
      for (char &c : b)
        c = char(128 + rng() % 3);
      q.offer(k, b);
      if (abs(int(n) - int(b.size())) > clamp(int(n / 2), 2, 5))
        continue;
      vector<int> prev(n + 1);
      for (char ch : b) {
        auto cur = prev;
        for (unsigned i = 1; i <= n; i++)
          cur[i] = ch == a[i - 1] ? prev[i - 1] + 1 : max(cur[i - 1], prev[i]);
        prev = cur;
      }
      int num = 200 * prev[n], den = int(n + b.size());
      if (num >= 55 * den)
        wanted.emplace_back(-((num + den / 2) / den), k);
    }
    sort(wanted.begin(), wanted.end());
    assert(unsigned(q.end() - q.begin()) == min(4U, unsigned(wanted.size())));
    unsigned i = 0;
    for (auto r : q) {
      assert(r.id == wanted[i].second && int(r.score) == -wanted[i].first);
      i++;
    }
  }
  aff::PhraseRank model{};
  aff::PhraseRank::Features x{};
  x[38] = 1024;
  model.weights[39] = 1024;
  aff::ReviewPath<1> path;
  assert(path.reset(1) && path.begin(0) && path.offer(1, 42, model, x, 0));
  int selected = 0;
  path.suggestions([&](auto, auto, unsigned id) { selected = id; });
  assert(selected == 42);
}
