#include "join.hpp"
#include <cassert>
int main() {
  aff::JoinCounts c{1024,0,16,8,4,0,0,0,0,0,0};
  assert(!c.score(false));
  assert(c.score(true).value() == 5);
  c.a_b = 1;
  assert(!c.score(true));
  c.a_b = 0;
  c.left = 16;
  c.left_a = 1;
  assert(c.score(true).value() == 3);
  c.left_joined = 1;
  assert(c.score(true).value() == 7);
  c.left_joined = 5;
  assert(!c.score(true));
  c.left_joined = 0;
  c.joined = 0;
  assert(!c.score(true));
  c.joined = 4;
  c.total = 0;
  assert(!c.score(true));
  c = {1024,0,0,0,4,0,0,0,0,0,0};
  assert(c.score(true).value() == 26);
}
