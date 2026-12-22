#include "phrase_vote.hpp"
#include <cassert>
int main() {
  aff::PhraseVote p{2,1,1,0,0,1,1,2,0,31,0,0,3,0};
  assert(p.score(true).value() == 6.0);
  assert(!p.score(false));
  p.votes=0;
  assert(!p.score(true));
  p.votes=3;
  assert(!p.score(true));
  p.votes=2;
  p.left_before=7;
  assert(p.score(true).value()==6.0);
  p.target=0;
  assert(!p.score(true));
  p.target=3;
  p.unknown_target=2;
  assert(!p.score(true));
  p.unknown_target=0;
  p.source_words=1;
  assert(!p.score(true));
}
