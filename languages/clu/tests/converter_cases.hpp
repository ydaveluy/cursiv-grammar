#pragma once

#include <string_view>
#include <utility>

#include "clu/CluGrammar.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"

namespace clu_converter_cases {

inline void run(const cursiv::Parser& parser) {
  for (const std::string_view text :
       {R"clu("\1")clu", R"clu("\12")clu", R"clu('\1')clu", R"clu('\12')clu",
        R"clu("\12x")clu", R"clu("\400")clu", R"clu("\q")clu",
        R"clu("\")clu"}) {
    const auto converted = clu::strip_quotes(text);
    REQUIRE(!converted);
    CHECK(!converted.error.empty());
  }
  for (const auto [text, expected] :
       {std::pair<std::string_view, std::string_view>{R"clu("")clu", ""},
        {R"clu("abc")clu", "abc"},
        {R"clu("\123")clu", "S"},
        {R"clu('\123')clu", "S"},
        {R"clu("\377")clu", std::string_view("\xff", 1)},
        {R"clu("\000")clu", std::string_view("\0", 1)},
        {R"clu("\n\N\t\T\p\P\b\B\r\R\v\V\'\"\\")clu",
         "\n\n\t\t\f\f\b\b\r\r\v\v'\"\\"}}) {
    const auto converted = clu::strip_quotes(text);
    REQUIRE(converted);
    CHECK(*converted.value == expected);
  }
  const auto result = parser.parse(
      R"clu(p = proc () x: string := "\12" end p)clu", cursiv::kNoCancel);
  CHECK(!result.accepted || result.cst().recovered() ||
        !result.diagnostics.empty());
}

}  // namespace clu_converter_cases
