#include "history.hpp"
#include <cassert>
int main() {
  using namespace aff;
  HistoryEvent e[]={{1,5,6,7},{1,5,6,7},{2,5,6,9},{3,5,6,10},{4,0,6,11},{5,0,6,7}};
  auto transfer=HistoryPolicy::Transfer;
  assert(suggest_history(e,1,6,7,true).target==5);
  assert(!suggest_history(e,2,6,7,true,transfer).target);
  assert(!suggest_history(e,3,6,8,true,transfer).target);
  assert(suggest_history(e,4,6,8,true,transfer).priority==3);
  assert(!suggest_history(e,5,6,8,true,transfer).target);
  assert(!suggest_history(e,6,6,7,true,transfer).target);
  assert(!suggest_history(e,5,6,7,true).target);
  assert(!suggest_history(e,1,6,7,false).target);
  assert(!suggest_history(e,129,6,7,true).target);
  assert(!suggest_history(nullptr,1,6,7,true).target);
  e[1].target=42;
  assert(!suggest_history(e,2,6,7,true).target);
  e[0]={1,5,0,0};
  assert(!suggest_history(e,1,0,0,true).target);
  e[0]={1,5,0,7};
  assert(suggest_history(e,1,0,7,true).priority==11);
}
