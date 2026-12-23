#include "pair_index.hpp"
#include <cassert>
#include <random>
#include <limits>
#include <iostream>
using aff::PairIndex;
int main(){
  std::vector<PairIndex::Item> a{{0,1},{1,2},{2,-5},{UINT64_MAX,3},
    {std::uint64_t(1)<<46,4},{(std::uint64_t(1)<<46)-1,5}};
  std::mt19937_64 rng(55);
  for(int i=0;i<100000;++i)a.emplace_back(rng(),float(i%91)/3);
  auto index=PairIndex(a);
  for(auto [k,v]:a)assert(index.get(k)==v);
  assert(index.get(3,-1)==-1 && index.get(UINT64_MAX-1)==0);
  assert(PairIndex({}).get(7,42)==42);
  bool rejected=false;
  try{PairIndex t({{7,1},{7,2}});}catch(const std::invalid_argument&){rejected=true;}
  assert(rejected);
  rejected=false;
  try{PairIndex t({{5,std::numeric_limits<float>::infinity()}});}
  catch(const std::invalid_argument&){rejected=true;}
  assert(rejected);
  a.clear();
  for(int i=0;i<=262144;++i)a.emplace_back(i,float(i));
  rejected=false;
  try{PairIndex t(std::move(a));}catch(const std::length_error&){rejected=true;}
  assert(rejected);
  std::cout<<"Pair index checks passed\n";
}
