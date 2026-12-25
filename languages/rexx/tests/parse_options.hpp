#pragma once

#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "rexx/ast.hpp"

namespace rexx_parse_options {
namespace ast = rexx::ast;

inline void parents(const auto& language, const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  bool okay = true;
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
    if (!seen.insert(&node).second) {
      okay = false;
      return;
    }
    language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          okay &= child.parent == &node &&
                  parsed.cst().contains(node.cstNodeId, child.cstNodeId);
          self(self, child);
        });
  };
  visit(visit, *parsed.value);
  CHECK(okay && seen.size() == parsed.nodes().size());
}
inline void run(const auto& language) {
  struct Positive {
    const char* source;
    bool upper;
    bool lower;
    bool caseless;
    ast::ParseSource kind;
  };
  const Positive tests[] = {
      {"PARSE LOWER VAR Text a 'X' b\n", false, true, false,
       ast::ParseSource::Var},
      {"PARSE CASELESS VALUE 'AbC' WITH a 'B' b\n", false, false, true,
       ast::ParseSource::Value},
      {"PARSE UPPER CASELESS ARG a,b\n", true, false, true,
       ast::ParseSource::Arg},
      {"PARSE CASELESS UPPER PULL a\n", true, false, true,
       ast::ParseSource::Pull},
      {"PARSE LOWER CASELESS SOURCE os .\n", false, true, true,
       ast::ParseSource::Source},
      {"PARSE CASELESS LOWER VERSION v\n", false, true, true,
       ast::ParseSource::Version},
      {"PARSE LINEIN line\n", false, false, false, ast::ParseSource::Linein},
      {"PARSE EXTERNAL line\n", false, false, false,
       ast::ParseSource::External},
      {"parse lower caseless var lower caseless linein\n", false, true, true,
       ast::ParseSource::Var}};
  for (const auto& test : tests) {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.parser, test.source, test.source);
    const auto* root = cursiv::ast_cast<ast::Block>(parsed.value);
    const auto* parse = root && root->body.size() == 1
                            ? cursiv::ast_cast<ast::ParseStmt>(root->body[0])
                            : nullptr;

    REQUIRE(parse);
    CHECK(parse->upper == test.upper);
    CHECK(parse->lower == test.lower);
    CHECK(parse->caseless == test.caseless);
    CHECK(parse->source == test.kind);
    REQUIRE(!parse->templates.empty());
    parents(language, parsed);
    REQUIRE(test.kind != ast::ParseSource::Var || parse->varName == "Text" ||
            parse->varName == "lower");
    if (test.kind == ast::ParseSource::Value) {
      const auto* string = cursiv::ast_cast<ast::StringLit>(parse->valueExpr);
      REQUIRE(string);
      CHECK(string->value == "AbC");
      REQUIRE(parse->templates.size() == 1);
      REQUIRE(parse->templates[0]->items.size() == 3);
    }
    CHECK(test.kind != ast::ParseSource::Arg || parse->templates.size() == 2);
  }
  const std::string names =
      "lower=1;caseless=2;linein=3;lower:;say lower caseless linein\n";
  const auto named = cursiv::test::expectCleanParse(*language.parser, names);
  const auto* namesRoot = cursiv::ast_cast<ast::Block>(named.value);

  REQUIRE(namesRoot);
  REQUIRE(namesRoot->body.size() == 5);
  REQUIRE(cursiv::ast_cast<ast::Assignment>(namesRoot->body[0]));
  REQUIRE(cursiv::ast_cast<ast::Label>(namesRoot->body[3]));
  REQUIRE(cursiv::ast_cast<ast::SayStmt>(namesRoot->body[4]));
  parents(language, named);
  for (const char* text :
       {"PARSE UPPER LOWER ARG x\n", "PARSE LOWER UPPER ARG x\n",
        "PARSE CASELESS CASELESS ARG x\n", "PARSE UPPER UPPER ARG x\n",
        "PARSE LOWER LOWER ARG x\n", "PARSE LOWER CASELESS UPPER ARG x\n",
        "PARSE LOWER\n", "PARSE CASELESS\n"}) {
    const auto parsed = language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
}
}  // namespace rexx_parse_options
