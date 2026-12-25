#pragma once

#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "focal/ast.hpp"

namespace focal_commands {
namespace ast = focal::ast;

inline void parents(const auto& language, const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) -> void {
    const bool first_visit = seen.insert(&node).second;
    CHECK(first_visit);
    if (!first_visit) return;
    language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          CHECK(child.parent == &node);
          CHECK(parsed.cst().contains(node.cstNodeId, child.cstNodeId));
          self(self, child);
        });
  };
  visit(visit, *parsed.value);
  CHECK(seen.size() == parsed.nodes().size());
}
inline void run(const auto& language) {
  const std::string source =
      "ERASE\nE ALL\nERASE 2.0\nE 2\nERASE 2.01\nMODIFY 5.41\nM 7.01\n"
      "01.01 SET X=2\nTYPE \"direct\"\nTYPE \"open\nTYPE \"next\"\n"
      "01.02 ASK \"PROMPT\",X\nWRITE ALL\n";
  const auto parsed = cursiv::test::expectCleanParse(*language.parser, source);

  parents(language, parsed);
  const auto* program = cursiv::ast_cast<ast::Program>(parsed.value);
  REQUIRE(program);
  REQUIRE(program->statements.size() == 13);
  for (std::size_t i = 0; i < program->statements.size(); ++i)
    CHECK((program->statements[i]->number != nullptr) == (i == 7 || i == 11));
  const auto erase = [&](std::size_t i) {
    return cursiv::ast_cast<ast::EraseCommand>(program->statements[i]->command);
  };
  const auto* bare = erase(0);
  const auto* all = erase(1);
  const auto* groupLine = erase(2);
  const auto* group = erase(3);
  const auto* line = erase(4);
  const auto* modify =
      cursiv::ast_cast<ast::ModifyCommand>(program->statements[5]->command);
  const auto* shortModify =
      cursiv::ast_cast<ast::ModifyCommand>(program->statements[6]->command);
  REQUIRE(bare);
  REQUIRE(!bare->all);
  REQUIRE(!bare->group);
  REQUIRE(!bare->target);
  REQUIRE(all);
  REQUIRE(all->all);
  REQUIRE(groupLine);
  REQUIRE(groupLine->target);
  CHECK(groupLine->target->group == 2);
  CHECK(groupLine->target->line == 0);
  REQUIRE(group);
  CHECK(group->group == 2);
  REQUIRE(!group->target);
  REQUIRE(line);
  REQUIRE(line->target);
  CHECK(line->target->line == 1);
  REQUIRE(modify);
  REQUIRE(modify->target);
  CHECK(modify->target->group == 5);
  CHECK(modify->target->line == 41);
  REQUIRE(shortModify);
  REQUIRE(shortModify->target);
  CHECK(shortModify->target->group == 7);
  CHECK(shortModify->target->line == 1);
  for (std::size_t i = 8; i <= 10; ++i) {
    const auto* type =
        cursiv::ast_cast<ast::TypeCommand>(program->statements[i]->command);
    const auto* text = type && type->items.size() == 1
                           ? std::get_if<std::string_view>(&type->items[0])
                           : nullptr;
    REQUIRE(text);
    CHECK(*text == (i == 8 ? "direct" : i == 9 ? "open" : "next"));
  }
  for (const std::string& text :
       {std::string("TYPE \"open\rTYPE \"next\""),
        std::string("TYPE \"open\r\nTYPE \"next\""),
        std::string("TYPE \"open\nTYPE \"next\""),
        std::string("TYPE \"open\nTYPE \"next\"\n")}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, text, text);
    const auto* root = cursiv::ast_cast<ast::Program>(result.value);

    REQUIRE(root);
    REQUIRE(root->statements.size() == 2);
    parents(language, result);
  }
  for (const char* text : {"MODIFY", "M", "MODIFY ALL", "MODIFY 2",
                           "ERASE ALL 1.01", "ERASE 1.01,2.01", "HELP"}) {
    const auto result = language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  for (const char* arithmetic : {"TYPE 1+2\n", "TYPE 1 + 2\n", "TYPE 1-2\n"}) {
    const auto result = cursiv::test::expectCleanParse(*language.parser,
                                                       arithmetic, arithmetic);
    const auto* root = cursiv::ast_cast<ast::Program>(result.value);
    const auto* type =
        root && root->statements.size() == 1
            ? cursiv::ast_cast<ast::TypeCommand>(root->statements[0]->command)
            : nullptr;
    const auto* item = type && type->items.size() == 1
                           ? std::get_if<ast::Expression*>(&type->items[0])
                           : nullptr;
    const auto* sum =
        item ? cursiv::ast_cast<ast::BinaryExpression>(*item) : nullptr;

    REQUIRE(sum);
    CHECK(sum->op ==
          (std::string_view(arithmetic).find('-') != std::string_view::npos
               ? ast::Operator::subtract
               : ast::Operator::add));
  }
  for (const char* text : {"TYPE 2++4", "SET A=2++4"}) {
    const auto result = language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  const std::string signedValues = "TYPE -1,+2\n";
  const auto signedResult =
      cursiv::test::expectCleanParse(*language.parser, signedValues);
  const auto* signedRoot = cursiv::ast_cast<ast::Program>(signedResult.value);
  const auto* signedType = signedRoot && signedRoot->statements.size() == 1
                               ? cursiv::ast_cast<ast::TypeCommand>(
                                     signedRoot->statements[0]->command)
                               : nullptr;

  REQUIRE(signedType);
  REQUIRE(signedType->items.size() == 2);
  parents(language, signedResult);
  for (std::size_t i = 0; i < 2; ++i) {
    const auto* item = std::get_if<ast::Expression*>(&signedType->items[i]);
    const auto* number =
        item ? cursiv::ast_cast<ast::NumberLiteral>(*item) : nullptr;
    REQUIRE(number);
    CHECK(number->value == (i == 0 ? -1 : 2));
  }
}
}  // namespace focal_commands
