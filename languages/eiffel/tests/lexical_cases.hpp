#pragma once

#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "eiffel/ast.hpp"

namespace eiffel_lexical {

inline void parents(const cursiv::AstReflection& reflection,
                    const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  bool okay = true;
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
    if (!seen.insert(&node).second) {
      okay = false;
      return;
    }
    reflection.visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          okay &= child.parent == &node &&
                  parsed.cst().contains(node.cstNodeId, child.cstNodeId);
          self(self, child);
        });
  };
  visit(visit, *parsed.value);
  CHECK(okay && seen.size() == parsed.nodes().size());
}
inline void run(const cursiv::Parser& parser,
                const cursiv::AstReflection& reflection) {
  for (const char* source : {"class EnD end", "class CURRENT end",
                             "class C feature ReSuLt: STRING end"}) {
    const auto parsed = parser.parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  {
    constexpr auto source = "class ENDING feature result_value: STRING end";
    cursiv::test::expectCleanParse(parser, source, source);
  }
  struct Positive {
    const char* literal;
    const char* type;
  };
  const Positive valid[] = {{"1__234", "INTEGER"},
                            {"0b10__01", "INTEGER"},
                            {"0c7_7", "INTEGER"},
                            {"0xA__F", "INTEGER"},
                            {"123456789012345678901234567890", "INTEGER"},
                            {"1_000.2_5E+1_0", "REAL"},
                            {".5_0", "REAL"},
                            {"1_0.", "REAL"},
                            {"1.E-2", "REAL"},
                            {"0.0", "REAL"},
                            {"'%/0x3B/'", "CHARACTER"},
                            {"'%/0b111/'", "CHARACTER"},
                            {"'%/0c77/'", "CHARACTER"},
                            {"'%N'", "CHARACTER"},
                            {"'%%'", "CHARACTER"},
                            {R"e("a%Nb%/0x3B/%%")e", "STRING"},
                            {R"e("a%"b")e", "STRING"},
                            {"\"a% \r\n %b\"", "STRING"},
                            {"\"a% \r %b\"", "STRING"},
                            {R"e("x[{[
text ]x[{" occurs inside a line
]x[{")e",
                             "STRING"},
                            {R"e("tag{part{
body
}tag{part")e",
                             "STRING"},
                            {"\"tag[\nbody\n\t]tag\"", "STRING"},
                            {"\"[\n]\"", "STRING"},
                            {"\"{\r\nbody\r\n}\"", "STRING"}};
  for (const auto& test : valid) {
    const std::string source = std::string("class C feature value: ") +
                               test.type + " = " + test.literal + " end";
    const auto parsed = cursiv::test::expectCleanParse(parser, source, source);
    const auto* type = cursiv::ast_cast<eiffel::ast::ClassDecl>(parsed.value);
    const auto* declaration = type && type->features.size() == 1 &&
                                      type->features[0]->features.size() == 1
                                  ? type->features[0]->features[0]
                                  : nullptr;

    REQUIRE(declaration);
    REQUIRE(declaration->value);
    CHECK(declaration->value->explicitValue == test.literal);
    parents(reflection, parsed);
  }
  for (const char* literal : {"0b2",
                              "0c8",
                              "0xG",
                              "12AF",
                              "123_",
                              "0x_AF",
                              "1e2",
                              "1_.0",
                              "1.0_",
                              "1.0e_2",
                              "1.0e2_",
                              "'%?'",
                              "'%Z'",
                              "'%/0b2/'",
                              "'%/0x_F/'",
                              "\"bad%?\"",
                              "\"bad%Z\"",
                              "\"raw\nline\"",
                              "\"tag[\nbody ]tag\"",
                              "\"tag[\nbody\n]other\"",
                              "\"tag{\nbody\n]tag\"",
                              "\"tag name[\nbody\n]tag name\""}) {
    const std::string source =
        std::string("class C feature value: STRING = ") + literal + " end";
    const auto parsed = parser.parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
}
}  // namespace eiffel_lexical
