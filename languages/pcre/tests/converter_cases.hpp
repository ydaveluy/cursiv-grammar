#pragma once

#include <string>
#include <string_view>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "pcre/PcreGrammar.hpp"

namespace pcre_converter_cases {

inline void run(const cursiv::Parser& parser) {
  const auto error = [](const auto& result) {
    return !result && !result.error.empty();
  };
  for (std::string_view text : {"", "(", "(?", "(?#", "(?#body", "a(?#)",
                                "(?!a)", "(?#body]", "(?#a)b)", "(?#a)(?#b)"})
    CHECK(error(pcre::comment_text(text)));
  for (const auto [text, expected] :
       {std::pair<std::string_view, std::string_view>{"(?#)", ""},
        {"(?#note)", "note"},
        {"(?#line\nnext)", "line\nnext"},
        {"(?#\\text)", "\\text"}}) {
    const auto result = pcre::comment_text(text);
    CHECK(result && *result.value == expected);
  }
  for (std::string_view text : {"", "'", "{", "a", "aa", "[]", "()", "<>",
                                "'a\"", "{a'", "'''", "{}}", "'a'b'", "{a}b}"})
    CHECK(error(pcre::callout_text(text)));
  for (char open : std::string_view("'\"`^%#${")) {
    const char close = open == '{' ? '}' : open;
    const std::string empty = std::string(1, open) + close;
    const auto noText = pcre::callout_text(empty);
    CHECK(noText && noText.value->empty());
    const std::string source =
        std::string(1, open) + "a" + close + close + "b" + close;
    const std::string expected = std::string("a") + close + "b";
    const auto result = pcre::callout_text(source);
    CHECK(result && *result.value == expected);
  }
  for (std::string_view text :
       {"", "\\", "1", "/1", "\\0", "\\01", "\\-1", "\\+1", "\\1x", "\\1 ",
        "\\9223372036854775808", "\\18446744073709551615"})
    CHECK(error(pcre::backref_number(text)));
  CHECK(error(pcre::backref_number(std::string_view("\\1\0x", 4))));
  for (const auto [text, expected] :
       {std::pair<std::string_view, std::int64_t>{"\\1", 1},
        {"\\7", 7},
        {"\\8", 8},
        {"\\9", 9},
        {"\\89", 89},
        {"\\65535", 65535},
        {"\\9223372036854775807", INT64_MAX}}) {
    const auto result = pcre::backref_number(text);
    CHECK(result && *result.value == expected);
  }
  for (const std::string_view source :
       {"(?#", "(?#body", "(?C'", "(?C'body)", "(?C{body)", "(?C'a'b')",
        "(?C{a}b})", "\\9999999999999999999999999999999999999999999999"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

}  // namespace pcre_converter_cases
