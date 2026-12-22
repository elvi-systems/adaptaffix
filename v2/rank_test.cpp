#include "rank.hpp"
#include <cassert>
#include <vector>
int main() {
  aff::RankModel m;
  aff::RankModel::Features x{};
  m.weights[1] = 1024;
  aff::ReviewPath<3> path;
  std::vector<unsigned> ids;
  auto collect = [&](auto, auto, unsigned id) { ids.push_back(id); };
  assert(!path.begin(0) && !path.suggestions(collect));
  assert(path.reset(3) && !path.begin(1) && path.begin(2));
  assert(!path.offer(3, 0, m, x, 0) && !path.offer(4, 5, m, x, 0));
  x[0] = 2048;
  assert(path.offer(3, 1, m, x, 1024));
  assert(!path.suggestions(collect));
  assert(path.begin(1) && path.begin(0) && !path.begin(0));
  assert(path.offer(3, 2, m, x, 1024)); // equal to skipping
  assert(path.offer(2, 3, m, x, 1024)); // better path
  assert(path.offer(1, 4, m, x, 1024)); // equal, keep first
  assert(path.suggestions(collect) && ids == std::vector<unsigned>({3, 1}));
  assert(!path.reset(4) && !path.suggestions(collect));
  assert(path.reset(0) && path.suggestions(collect));
  assert(path.reset(1) && path.begin(0) && path.offer(1, 9, m, x, 2048));
  assert(path.suggestions(collect) && ids.size() == 2);
  for (auto &w : m.weights)
    w = -32768;
  for (auto &v : x)
    v = -32768;
  assert(m.score(x) == 34LL * 32768 * 32768 - 32768LL * 1024);
}
