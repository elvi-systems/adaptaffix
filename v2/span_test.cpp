#include "spans.hpp"
#include <cassert>
using namespace aff;
int main(int argc, char **argv) {
  assert(argc == 2);
  Engine e(argv[1], true);
  Spans s(e);
  Tail tail;
  tail.pool = string(1, char(5)) + "kitap";
  tail.idx = {Tail::prefix(tail.key("kitap"))};
  assert(tail.lookup("kitab") == Words{"kitap"});
  assert(tail.lookup("kalem").empty());
  for (auto &a : e.lex.words)
    for (auto &b : e.lex.words)
      assert(s.directory.lookup(e.lex, hashword(a.w), hashword(b.w)) ==
             e.lex.pair(a.w, b.w));
  auto has = [&](string text, int pos, string kind, string expected) {
    for (auto &arc : s.options(split(text), pos))
      if (arc.reason == kind && arc.out == split(expected))
        return true;
    return false;
  };
  s.phrases.load(argv[1]);
  assert(has("yarınsabaherken", 0, "respacing", "yarın sabah erken"));
  assert(has("yarınsabaherkan", 0, "channel", "yarın sabah erken"));
  assert(!has("yarınsilme", 0, "respacing", "yarın silme"));
  assert(has("yarınsabah", 0, "split", "yarın sabah"));
  assert(has("sa bah", 0, "join", "sabah"));
  assert(has("yarı nsabah", 0, "boundary", "yarın sabah"));
  assert(has("yarın erken", 0, "missing", "yarın sabah"));
  assert(has("kitab", 0, "phon", "kitap"));
  assert(s.options({"2026"}, 0).empty());
  assert(s.options({"silme"}, 0).empty());
  e.mem.learn(split("biz menestik aldık"), 1, "mnestic");
  e.mem.learn(split("biz menestik sattık"), 1, "mnestic");
  assert(has("biz menestik yaptık", 1, "personal", "mnestic"));
  auto phrase = split("bir iki üç dört beş altı");
  Words w;
  for (int i = 1; i <= 6; i++) {
    w.insert(w.end(), phrase.begin(), phrase.end());
    vector<vector<Arc>> graph(w.size());
    loops(w, graph);
    assert(decode(w, graph, 3.25f) == (i >= 5 ? phrase : w));
  }
  vector<vector<Arc>> g(2);
  g[0] = {{2, {"joined"}, 8, "join"}, {1, {"a"}, 5, "word"}};
  g[1] = {{2, {"b"}, 5, "word"}};
  assert(decode({"x", "y"}, g, 1) == split("a b"));
  assert(decode({"x", "y"}, g, 3) == split("joined"));
}
