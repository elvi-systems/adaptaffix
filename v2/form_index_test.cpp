#include "form_index.hpp"
#include <cassert>
#include <cstdlib>
#include <iostream>
using namespace std;
int distance_ref(const string& a,const string& b){
  vector<int> v(b.size()+1);
  iota(v.begin(),v.end(),0);
  for(char c:a){
    int prev=v[0]++;
    for(size_t j=0;j<b.size();++j){
      int old=v[j+1];
      v[j+1]=min({old+1,v[j]+1,prev+(b[j]!=c)});
      prev=old;
    }
  }
  return v.back();
}
int main(){
  vector<string> forms={""};
  for(int i=0;i<5;++i){
    auto size=forms.size();
    for(size_t j=0;j<size;++j) if(forms[j].size()==size_t(i))
      for(char c:string("a\0\xff",3)) forms.push_back(forms[j]+c);
  }
  forms.push_back("a");
  aff::FormIndex index(forms.size(),[&](size_t i){return string_view(forms[i]);});
  for(auto& key:forms){
    vector<unsigned> got,want;
    index.each(key,[&](unsigned i){got.push_back(i);});
    for(unsigned i=0;i<forms.size();++i)
      if(distance_ref(key,forms[i])<=1)want.push_back(i);
    sort(got.begin(),got.end());
    assert(got==want);
  }
  aff::FormIndex empty(0,[](size_t){return string();});
  empty.each("",[](unsigned){abort();});
  cout<<"Form index exact through "<<forms.size()*forms.size()<<" pairs\n";
}
