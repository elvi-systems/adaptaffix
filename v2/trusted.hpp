#pragma once
#include <algorithm>
#include <istream>
#include <stdexcept>
#include <string>
#include <vector>

namespace aff {
// Per-language, explicit user vocabulary. No raw transcripts are needed.
class TrustedForms {
  std::vector<std::string> words;
public:
  void load(std::istream& in) {
    std::vector<std::string> next;
    std::string word;
    char c;
    auto finish = [&]() {
      if (word.empty()) return;
      if (next.size() == 4096) throw std::length_error("too many trusted forms");
      next.push_back(word);
      word.clear();
    };
    while (in.get(c)) {
      if (c == '\n') { finish(); continue; }
      if (static_cast<unsigned char>(c) <= 32 || c == 127 || word.size() >= 32)
        throw std::invalid_argument("expected one trusted form per line (1-32 bytes)");
      word.push_back(c);
    }
    if (in.bad() || !in.eof()) throw std::runtime_error("trusted vocabulary read failure");
    finish();
    std::sort(next.begin(), next.end());
    next.erase(std::unique(next.begin(), next.end()), next.end());
    words.swap(next);
  }
  bool contains(const std::string& w) const {
    return std::binary_search(words.begin(),words.end(),w);
  }
  template<class Graph, class Tokens>
  void filter(const Tokens& input, Graph& graph) const {
    if (words.empty()) return;
    if (input.size()!=graph.size()) throw std::invalid_argument("unaligned trusted form input");
    for (std::size_t i=0;i<input.size();++i) {
      auto& arcs=graph[i];
      arcs.erase(std::remove_if(arcs.begin(),arcs.end(),[&](const auto& a){
        auto end=static_cast<std::size_t>(a.end);
        if (end<=i || end>input.size()) return true;
        auto next=a.out.begin();
        for (auto j=i;j<end;++j) {
          if (!contains(input[j])) continue;
          next=std::find(next,a.out.end(),input[j]);
          if (next==a.out.end()) return true;
          ++next;
        }
        return false;
      }),arcs.end());
    }
  }
};
}
