#include "sequence.hpp"
#include <cassert>
#include <limits>
#include <random>
#include <vector>
#include <iostream>
using namespace aff;
using Graph = std::vector<std::vector<SequenceArc>>;
double link(unsigned a,unsigned b){return a==3 && b==4 ? 6 : 0;}
double exhaustive(const Graph& g, unsigned i, unsigned p) {
  if (i==g.size()) return 0;
  double v=-1e99;
  for (auto a:g[i])
    v=std::max(v,a.local+link(p,a.first)+exhaustive(g,a.end,a.last?a.last:p));
  return v;
}
int main(){
  SequenceSearch<8,12> model;
  Graph g{{{1,1,1,0,true},{1,3,3,-2,false}},{{2,2,2,0,true},{2,4,4,-2,false}}};
  auto count=[&](auto i){return g[i].size();};
  auto get=[&](auto i,auto k){return g[i][k];};
  auto solve=[&]{return model.solve(g.size(),count,get,link);};
  auto r=solve();
  assert(r.status==SequenceStatus::ok && r.edits==2 && r.score==2);
  assert(r.choice[0]==2 && r.choice[1]==2);
  SequenceSearch<8,1> tiny;
  assert(tiny.solve(2,count,get,link).status==SequenceStatus::capacity);
  assert(model.solve(9,count,get,link).status==SequenceStatus::capacity);
  g={{{1,3,3,0,true}},{{2,0,0,-1,false}},{{3,4,4,0,true}}};
  assert(solve().score==5);
  g={{{1,1,1,0,false},{1,1,1,0,true}}};
  assert(solve().choice[0]==2);
  g[0][0].local=std::numeric_limits<double>::quiet_NaN();
  assert(solve().status==SequenceStatus::invalid);
  g={{{0,0,0,0,false}}};
  assert(solve().status==SequenceStatus::invalid);
  g={{}};
  assert(solve().status==SequenceStatus::no_path);
  g.clear();assert(solve().status==SequenceStatus::ok);
  std::mt19937 rng(54);
  for(int trial=0;trial<500;trial++){
    g.assign(1+rng()%7,{});
    for(unsigned i=0;i<g.size();i++){
      g[i].push_back({i+1,1,1,0,true});
      for(int k=0;k<3;k++){
        unsigned w=rng()%6;
        g[i].push_back({std::min(g.size(),i+1+rng()%2),w,w?unsigned(1+rng()%5):0,
                        double(int(rng()%12)-6),false});
      }
    }
    r=solve();
    assert(r.status==SequenceStatus::ok && r.score==exhaustive(g,0,0));
    unsigned p=0;double v=0;
    for(unsigned i=0;i<g.size();){
      auto a=g[i].at(r.choice[i]-1);
      v+=a.local+link(p,a.first);
      if(a.last)p=a.last;
      i=a.end;
    }
    assert(v==r.score);
  }
  std::cout<<"SequenceSearch<64,16> bytes "<<sizeof(SequenceSearch<64,16>)<<"\n";
}
