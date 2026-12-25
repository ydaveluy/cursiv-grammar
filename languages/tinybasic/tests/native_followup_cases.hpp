#pragma once
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "tinybasic/ast.hpp"
namespace tinybasic_native_followup {
template <class Language>
void run(const Language& language) {
  namespace a = tinybasic::ast;
  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser, "1 0 A=-2*3+4-5\n20GOTO1 2\n");
  const auto* root = result.template valueAs<a::Program>();

  REQUIRE(root);
  REQUIRE(root->lines.size() == 2);
  const auto* let = cursiv::ast_cast<a::LetStmt>(root->lines[0]->statement);
  const auto* sub = let ? cursiv::ast_cast<a::BinaryExpr>(let->value) : nullptr;
  const auto* add = sub ? cursiv::ast_cast<a::BinaryExpr>(sub->left) : nullptr;
  const auto* neg = add ? cursiv::ast_cast<a::Negate>(add->left) : nullptr;
  const auto* mul =
      neg ? cursiv::ast_cast<a::BinaryExpr>(neg->operand) : nullptr;
  const auto* jump = cursiv::ast_cast<a::GotoStmt>(root->lines[1]->statement);
  CHECK(root->lines[0]->number == 10);
  REQUIRE(jump);
  CHECK(jump->target == 12);
  REQUIRE(sub);
  CHECK(sub->op == a::Operator::subtract);
  REQUIRE(add);
  CHECK(add->op == a::Operator::add);
  REQUIRE(mul);
  CHECK(mul->op == a::Operator::multiply);
  std::unordered_set<const cursiv::AstNode*> seen;
  bool owned = true;
  auto walk = [&](auto&& self, const cursiv::AstNode& node) {
    if (!seen.insert(&node).second) {
      owned = false;
      return;
    }
    language.language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          owned &= child.parent == &node &&
                   result.cst().contains(node.cstNodeId, child.cstNodeId);
          self(self, child);
        });
  };
  walk(walk, *root);
  REQUIRE(owned);
  REQUIRE(seen.size() == result.nodes().size());
  for (const auto bad :
       {"10A=2*-3\n", "10A=2+-3\n", "10A=2++3\n", "10GOTO2147483648\n"}) {
    const auto r = language.language.parser->parse(bad, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
}
}  // namespace tinybasic_native_followup
