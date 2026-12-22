#include "gate.hpp"
#include <cassert>
#include <limits>
int main() {
  aff::ReviewGate g;
  assert(!g.choose(0));
  assert(!g.offer(0, NAN));
  assert(g.offer(0, -5));
  assert(g.offer(1, 6));
  assert(g.choose(6)->id == 1);
  assert(g.offer(2, 2));
  assert(g.choose(5)->score == 5);
  assert(!g.choose(5.001));
  assert(g.offer(3, 11));
  assert(g.choose(8)->id == 3);
  assert(!g.choose(std::nullopt));
  assert(!g.choose(std::numeric_limits<double>::infinity()));
  assert(g.offer(4, 11));
  assert(g.choose(5.5)->id == 3);
  assert(g.choose(5.5)->score == 5.5);
}
