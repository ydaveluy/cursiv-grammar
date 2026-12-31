#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "csv/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/utils/Cancellation.hpp"
namespace value_regressions {
struct Case {
  const char* name;
  std::string_view source;
  std::vector<std::vector<std::string>> rows;
};
inline void run(const auto& language) {
  const Case cases[] = {
      {"quoted_leading_space", "\" a\"\"b\",c\n", {{" a\"b", "c"}}},
      {"embedded_nul",
       std::string_view("a\0b,c\n", 6),
       {{std::string("a\0b", 3), "c"}}},
      {"empty", "", {}},
      {"one_field", "alpha", {{"alpha"}}},
      {"one_field_lf", "alpha\n", {{"alpha"}}},
      {"one_field_crlf", "alpha\r\n", {{"alpha"}}},
      {"one_field_cr", "alpha\r", {{"alpha"}}},
      {"ordinary", "a,b\nc,d\n", {{"a", "b"}, {"c", "d"}}},
      {"ordinary_no_final", "a,b\nc,d", {{"a", "b"}, {"c", "d"}}},
      {"ordinary_crlf", "a,b\r\nc,d\r\n", {{"a", "b"}, {"c", "d"}}},
      {"ordinary_cr", "a,b\rc,d\r", {{"a", "b"}, {"c", "d"}}},
      {"one_empty_lf", "\n", {{""}}},
      {"two_empty_lf", "\n\n", {{""}, {""}}},
      {"one_empty_crlf", "\r\n", {{""}}},
      {"two_empty_crlf", "\r\n\r\n", {{""}, {""}}},
      {"one_empty_cr", "\r", {{""}}},
      {"two_empty_cr", "\r\r", {{""}, {""}}},
      {"empty_middle", "a,,b\n", {{"a", "", "b"}}},
      {"empty_first", ",a\n", {{"", "a"}}},
      {"empty_last", "a,\n", {{"a", ""}}},
      {"empty_both", ",\n", {{"", ""}}},
      {"all_empty", ",,\n", {{"", "", ""}}},
      {"header_empty", "a,,b\nx,y,z\n", {{"a", "", "b"}, {"x", "y", "z"}}},
      {"data_empty", "a,b,c\nx,,z\n", {{"a", "b", "c"}, {"x", "", "z"}}},
      {"blank_between", "a,b\n\nc,d\n", {{"a", "b"}, {""}, {"c", "d"}}},
      {"blank_tail", "a,b\n\n", {{"a", "b"}, {""}}},
      {"blank_then_empty_fields", "\r\n,\r\n\r", {{""}, {"", ""}, {""}}},
      {"quoted_empty", "\"\",\"\"\n", {{"", ""}}},
      {"quoted_delimiter", "\"a,b\",c\n", {{"a,b", "c"}}},
      {"doubled_quotes", "\"a\"\"b\",c\n", {{"a\"b", "c"}}},
      {"quoted_lf", "\"a\nb\",c\n", {{"a\nb", "c"}}},
      {"quoted_crlf", "\"a\r\nb\",c\n", {{"a\r\nb", "c"}}},
      {"quoted_cr", "\"a\rb\",c\n", {{"a\rb", "c"}}},
      {"whitespace", " a , b \n", {{" a ", " b "}}},
      {"unicode", "élève,€,😀\n", {{"élève", "€", "😀"}}},
      {"last_quoted_no_final", "a,\"b\"", {{"a", "b"}}},
      {"heterogeneous",
       "a,b\nx\nx,y,z\n",
       {{"a", "b"}, {"x"}, {"x", "y", "z"}}},
      {"mixed_eol", "a,b\n\rc,d\r\n", {{"a", "b"}, {""}, {"c", "d"}}},
  };
  for (const auto& c : cases) {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  c.source, c.name);
    const auto* doc = r.template valueAs<csv::ast::Doc>();
    REQUIRE(doc);
    REQUIRE(doc->rows.size() == c.rows.size());
    for (std::size_t i = 0; i < c.rows.size(); ++i) {
      const auto* row = doc->rows[i];
      REQUIRE(row);
      CHECK(row->parent == doc);
      REQUIRE(row->fields.size() == c.rows[i].size());
      for (std::size_t k = 0; k < c.rows[i].size(); ++k) {
        REQUIRE(row->fields[k]);
        CHECK(row->fields[k]->parent == row);
        CHECK(row->fields[k]->text == c.rows[i][k]);
      }
    }
    std::size_t warnings = 0;
    for (std::size_t i = 1; i < c.rows.size(); ++i)
      warnings += c.rows[i].size() != c.rows[0].size();
    const auto validation = cursiv::test::validationHelper(
        language.language, std::string(c.source));
    CHECK(validation.diagnostics.size() == warnings);
    for (const auto& diagnostic : validation.diagnostics)
      CHECK(diagnostic.severity == cursiv::DiagnosticSeverity::Warning);
  }
  for (const std::string_view text : {"a\"b,c\n", " a\"b,\"c\"\n"}) {
    const auto r = language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK((!r.accepted || r.cst().recovered() || !r.diagnostics.empty()));
  }
}
}  // namespace value_regressions
