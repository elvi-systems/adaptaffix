#include "stable.hpp"
#include <cassert>
int main() {
  aff::StableAlignment scratch;
  static_assert(sizeof(scratch)<10000);
  std::uint32_t a[]={1,2,3}, b[]={1,4,3}, c[]={2,1}, d[]={1,1}, e[]={4};
  unsigned hits=0;
  auto one=[&](std::size_t i,std::size_t j){assert(i==1 && j==1); ++hits;};
  auto none=[](auto,auto){assert(false);};
  assert(scratch.substitutions(a,3,b,3,one) && hits==1);
  assert(scratch.substitutions(a,2,c,2,none));
  assert(scratch.substitutions(d,2,e,1,none));
  assert(scratch.substitutions(nullptr,0,b,3,none));
  assert(scratch.substitutions(b,3,nullptr,0,none));
  assert(!scratch.substitutions(a,97,b,3,none));
  assert(!scratch.substitutions(nullptr,1,b,3,none));
  aff::StableDelta z{1,0,0,.5,1};
  assert(z.score(true).value()==1.7 && !z.score(false));
  z.similarity=NAN;
  assert(!z.score(true));
}
