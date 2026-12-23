#include "cardinal.hpp"
#include <cassert>
#include <set>
#include <string>
#include <vector>
using namespace std;
using namespace aff;
using L=CardinalLanguage;
using W=vector<string>;
string text(CardinalWords w){
  string s;
  for(unsigned i=0;i<w.count;i++){if(i)s+=' ';s+=w.words[i];}
  return s;
}
int main(){
  for(auto lang:{L::Turkish,L::English,L::Spanish}){
    set<string> forms;
    for(int i=0;i<10000;++i){
      auto value=text(spell_cardinal(to_string(i),lang));
      assert(!value.empty() && forms.insert(value).second);
    }
    for(auto bad:{"","-1","007","3.1","2,5","2nd","9:00","10000","1 2","４"})
      assert(!spell_cardinal(bad,lang).count);
  }
  assert(text(spell_cardinal("0",L::Turkish))=="sıfır");
  assert(text(spell_cardinal("1101",L::Turkish))=="bin yüz bir");
  assert(text(spell_cardinal("4343",L::Turkish))=="dört bin üç yüz kırk üç");
  assert(text(spell_cardinal("2016",L::English))=="two thousand sixteen");
  assert(text(spell_cardinal("40",L::English))=="forty");
  assert(text(spell_cardinal("100",L::Spanish))=="cien");
  assert(text(spell_cardinal("101",L::Spanish))=="ciento uno");
  assert(text(spell_cardinal("1526",L::Spanish))=="mil quinientos veintiséis");
  assert(text(spell_cardinal("9999",L::Spanish))=="nueve mil novecientos noventa y nueve");
  W x={"tam","21","gün"};
  assert(text(review_cardinal(x,1,W{"tam","yirmi","bir","gün"},L::Turkish))=="yirmi bir");
  for(W a:{W{},W{"tam","yirmi"},W{"tam","yirmi","iki","gün"},W{"bu","tam","yirmi","bir","gün"},
           W{"tam","yirmi","bir","gün","tam","yirmi","bir","gün"}})
    assert(!review_cardinal(x,1,a,L::Turkish).count);
  assert(!review_cardinal(W{"3","4"},0,W{"three","4"},L::English).count);
  assert(!review_cardinal(W{"3"},0,W{"three"},L::English).count);
  assert(!review_cardinal(x,9,x,L::Turkish).count);
  assert(review_cardinal(W{"2","cats"},0,W{"two","cats"},L::English).count==1);
  assert(review_cardinal(W{"son","3"},1,W{"son","tres"},L::Spanish).count==1);
}
