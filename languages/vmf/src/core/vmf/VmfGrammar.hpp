#pragma once

#include <string>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "vmf/ast.hpp"

namespace vmf {

inline constexpr auto unquote = [](std::string_view text) -> std::string {
  text = text.substr(1, text.size() - 2);
  if (text.find_first_of("\\\r") == text.npos) return std::string(text);
  std::string out;
  out.reserve(text.size());
  for (std::size_t i = 0; i < text.size(); ++i) {
    char c = text[i];
    if (c == '\r') {
      if (i + 1 < text.size() && text[i + 1] == '\n') ++i;
      c = '\n';
    } else if (c == '\\' && i + 1 < text.size()) {
      c = text[++i];
      switch (c) {
        case 'n':
          c = '\n';
          break;
        case 't':
          c = '\t';
          break;
        case 'v':
          c = '\v';
          break;
        case 'b':
          c = '\b';
          break;
        case 'r':
          c = '\r';
          break;
        case 'f':
          c = '\f';
          break;
        case 'a':
          c = '\a';
          break;
        case '\n':
          continue;
        case '\\':
        case '"':
        case '\'':
        case '/':
        case '?':
          break;
        default:
          out += '\\';
      }
    }
    out += c;
  }
  return out;
};

struct Vmf : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct COMMENT : terminal<lit<"//"> + many(cr<R"(^\r\n)">)> {};
  struct QUOTEDSTRING
      : terminal<as<unquote>(
            lit<"\""> + many((lit<"\\"> + any) | cr<R"(^"\\)">) + lit<"\"">)> {
  };
  struct STRING : terminal<!lit<"/"> +
                           cr<R"(^"{} \t\r\n)"
                              "\xEF\xBB\xBF"> +
                           many(cr<R"(^"{} \t\r\n)">)> {};
  static constexpr auto key =
      flag<&ast::KeyValue::keyQuoted>(
          assign<&ast::KeyValue::key>(ref<QUOTEDSTRING>)) |
      assign<&ast::KeyValue::key>(ref<STRING>);
  static constexpr auto value =
      flag<&ast::KeyValue::valueQuoted>(
          assign<&ast::KeyValue::value>(ref<QUOTEDSTRING>)) |
      assign<&ast::KeyValue::value>(ref<STRING>);
  struct KeyValue
      : rule<key + ((!gap::line + value + &(gap::line | lit<"}"> | eof)) |
                    (lit<"{"> +
                     many(append<&ast::KeyValue::children>(ref<KeyValue>)) +
                     lit<"}">))> {};
  struct Document : rule<create<ast::Document> + option(lit<"\xEF\xBB\xBF">) +
                         many(append<&ast::Document::entries>(ref<KeyValue>))> {
  };
  using entry = Document;
  using ignored = WS;
  using hidden = list<COMMENT>;
};

}  // namespace vmf
