#include "trusted.hpp"
#include <cassert>
#include <sstream>
using namespace std;
struct Edge { int end; vector<string> out; };
int main() {
  aff::TrustedForms terms;
  istringstream src("ışık\nışık\n\nkart");
  terms.load(src);
  assert(terms.contains("ışık") && terms.contains("kart") && !terms.contains("kartı"));
  vector<string> input={"ışık","test"};
  vector<vector<Edge>> graph={{{1,{"x"}},{1,{"a","b"}},{2,{"c"}}},{{2,{"y"}}}};
  terms.filter(input,graph);
  assert(graph[0].empty());
  vector<string> repeated={"kart","ışık","kart"};
  vector<vector<Edge>> choices={{{3,{"kart","ışık"}},{3,{"ışık","kart","kart"}},
    {3,{"kart","x","ışık","kart"}},{3,{}},{4,{"kart"}}},{},{}};
  terms.filter(repeated,choices);
  assert(choices[0].size()==1 && choices[0][0].out.size()==4);
  assert(graph[1].size()==1);
  string tooMany;
  for (int i=0;i<4097;++i) tooMany+="a\n";
  for (auto bad : {string("a b"),string("a\0b",3),string(33,'x'),tooMany}) {
    istringstream in(bad);
    bool failed=false;
    try { terms.load(in); } catch(const logic_error&) { failed=true; }
    assert(failed && terms.contains("kart"));
  }
  istringstream empty("");
  terms.load(empty);
  assert(!terms.contains("kart"));
}
