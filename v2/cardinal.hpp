#pragma once
#include <array>
#include <string_view>

namespace aff {
enum class CardinalLanguage { Turkish, English, Spanish };
struct CardinalWords {
  std::array<std::string_view,8> words{};
  unsigned count=0;
  void append(std::string_view value) { words.at(count)=value; ++count; }
};
// Only call after a separate decision that the original token is a cardinal.
inline CardinalWords spell_cardinal(std::string_view text, CardinalLanguage lang) {
  CardinalWords out;
  if (text.empty() || text.size()>4 || (text.size()>1 && text.front()=='0')) return out;
  unsigned n=0;
  for (unsigned char c:text) {
    if (c<'0' || c>'9') return {};
    n=10*n+(c-'0');
  }
  using S=std::string_view;
  if (lang==CardinalLanguage::Turkish) {
    static constexpr S unit[]={"sıfır","bir","iki","üç","dört","beş","altı","yedi","sekiz","dokuz"};
    static constexpr S tens[]={"","on","yirmi","otuz","kırk","elli","altmış","yetmiş","seksen","doksan"};
    if (!n) out.append(unit[0]);
    if (n>=1000) {
      if (n>=2000) out.append(unit[n/1000]);
      out.append("bin"); n%=1000;
    }
    if (n>=100) {
      if (n>=200) out.append(unit[n/100]);
      out.append("yüz"); n%=100;
    }
    if (n>=10) out.append(tens[n/10]);
    if (n%10) out.append(unit[n%10]);
  } else if (lang==CardinalLanguage::English) {
    static constexpr S unit[]={"zero","one","two","three","four","five","six","seven","eight","nine",
      "ten","eleven","twelve","thirteen","fourteen","fifteen","sixteen","seventeen","eighteen","nineteen"};
    static constexpr S tens[]={"","","twenty","thirty","forty","fifty","sixty","seventy","eighty","ninety"};
    if (!n) out.append(unit[0]);
    if (n>=1000) { out.append(unit[n/1000]); out.append("thousand"); n%=1000; }
    if (n>=100) { out.append(unit[n/100]); out.append("hundred"); n%=100; }
    if (n>=20) { out.append(tens[n/10]); n%=10; }
    if (n) out.append(unit[n]);
  } else if (lang==CardinalLanguage::Spanish) {
    static constexpr S unit[]={"cero","uno","dos","tres","cuatro","cinco","seis","siete","ocho","nueve",
      "diez","once","doce","trece","catorce","quince","dieciséis","diecisiete","dieciocho","diecinueve",
      "veinte","veintiuno","veintidós","veintitrés","veinticuatro","veinticinco","veintiséis",
      "veintisiete","veintiocho","veintinueve"};
    static constexpr S tens[]={"","","","treinta","cuarenta","cincuenta","sesenta","setenta","ochenta","noventa"};
    static constexpr S hundreds[]={"","ciento","doscientos","trescientos","cuatrocientos","quinientos",
      "seiscientos","setecientos","ochocientos","novecientos"};
    if (!n) out.append(unit[0]);
    if (n>=1000) {
      if (n>=2000) out.append(unit[n/1000]);
      out.append("mil"); n%=1000;
    }
    if (n>=100) { out.append(n==100 ? S("cien") : hundreds[n/100]); n%=100; }
    if (n>=30) {
      out.append(tens[n/10]); n%=10;
      if (n) out.append("y");
    }
    if (n) out.append(unit[n]);
  }
  return out;
}
}

namespace aff {
// Review only. The host must verify the source span is an unsigned cardinal.
// Reject shifted evidence, adjacent digit tokens and repeated anchors.
template<class Tokens>
CardinalWords review_cardinal(const Tokens& input, std::size_t i,
                              const Tokens& alternate, CardinalLanguage lang) {
  if (i>=input.size() || input.size()<2) return {};
  auto digit=[](std::string_view s){
    return s.find_first_of("0123456789")!=std::string_view::npos;
  };
  if ((i && digit(input[i-1])) || (i+1<input.size() && digit(input[i+1]))) return {};
  const auto form=spell_cardinal(input[i],lang);
  if (!form.count || i>=alternate.size() || alternate.size()-i<form.count) return {};
  auto matches=[&](std::size_t pos) {
    if (i && (!pos || alternate[pos-1]!=input[i-1])) return false;
    if (!i && pos) return false;
    if (alternate.size()-pos<form.count) return false;
    auto right=pos+form.count;
    if (i+1==input.size()) {
      if (right!=alternate.size()) return false;
    } else if (right>=alternate.size() || alternate[right]!=input[i+1]) return false;
    for (unsigned k=0;k<form.count;++k)
      if (std::string_view(alternate[pos+k])!=form.words[k]) return false;
    return true;
  };
  if (!matches(i)) return {};
  for (std::size_t pos=0;pos<alternate.size();++pos)
    if (pos!=i && matches(pos)) return {};
  return form;
}
}
