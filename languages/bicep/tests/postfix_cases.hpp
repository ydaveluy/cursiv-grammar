#pragma once

#include <string>
#include <unordered_set>

#include "bicep/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace bicep_postfix {
namespace ast = bicep::ast;

inline void parents(const auto& language, const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
    const bool unseen = seen.insert(&node).second;
    CHECK(unseen);
    if (!unseen) return;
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
      "var safe = a.?b\nvar index = a[?1]\nvar last = a[^2]\n"
      "var both = a[?^3]\nvar resource = parent::child\nvar asserted = a!\n"
      "var chain = a!.?b[?^1]!.c\nvar cond = flag ? a : b\n"
      "var ordinary = a.b[0].f()\nvar spaced = a. /*marker*/ ?b\n";
  const auto parsed = cursiv::test::expectCleanParse(*language.parser, source);

  parents(language, parsed);
  const auto* root = cursiv::ast_cast<ast::Program>(parsed.value);
  REQUIRE(root);
  REQUIRE(root->body.size() == 10);
  const auto value = [&](std::size_t index) -> const ast::Expr* {
    const auto* variable =
        cursiv::ast_cast<ast::VariableDecl>(root->body[index]);
    return variable ? variable->value : nullptr;
  };
  const auto* safe = cursiv::ast_cast<ast::PropertyExpr>(value(0));
  const auto* index = cursiv::ast_cast<ast::IndexExpr>(value(1));
  const auto* last = cursiv::ast_cast<ast::IndexExpr>(value(2));
  const auto* both = cursiv::ast_cast<ast::IndexExpr>(value(3));
  const auto* resource = cursiv::ast_cast<ast::NamedAccessExpr>(value(4));
  const auto* asserted = cursiv::ast_cast<ast::NonNullExpr>(value(5));
  const auto* chain = cursiv::ast_cast<ast::PropertyExpr>(value(6));
  const auto* nonNull =
      chain ? cursiv::ast_cast<ast::NonNullExpr>(chain->object) : nullptr;
  const auto* innerIndex =
      nonNull ? cursiv::ast_cast<ast::IndexExpr>(nonNull->object) : nullptr;
  const auto* innerSafe =
      innerIndex ? cursiv::ast_cast<ast::PropertyExpr>(innerIndex->object)
                 : nullptr;
  const auto* firstAssertion =
      innerSafe ? cursiv::ast_cast<ast::NonNullExpr>(innerSafe->object)
                : nullptr;
  const auto* cond = cursiv::ast_cast<ast::CondExpr>(value(7));
  const auto* ordinary = cursiv::ast_cast<ast::MethodCallExpr>(value(8));
  const auto* ordinaryIndex =
      ordinary ? cursiv::ast_cast<ast::IndexExpr>(ordinary->object) : nullptr;
  const auto* ordinaryProperty =
      ordinaryIndex ? cursiv::ast_cast<ast::PropertyExpr>(ordinaryIndex->object)
                    : nullptr;
  const auto* spaced = cursiv::ast_cast<ast::PropertyExpr>(value(9));
  REQUIRE(safe);
  REQUIRE(safe->safe);
  CHECK(safe->property == "b");
  REQUIRE(index);
  REQUIRE(index->safe);
  REQUIRE(!index->fromEnd);
  REQUIRE(last);
  REQUIRE(!last->safe);
  REQUIRE(last->fromEnd);
  REQUIRE(both);
  REQUIRE(both->safe);
  REQUIRE(both->fromEnd);
  REQUIRE(resource);
  CHECK(resource->name == "child");
  REQUIRE(asserted);
  REQUIRE(chain);
  REQUIRE(!chain->safe);
  CHECK(chain->property == "c");
  REQUIRE(innerIndex);
  REQUIRE(innerIndex->safe);
  REQUIRE(innerIndex->fromEnd);
  REQUIRE(innerSafe);
  REQUIRE(innerSafe->safe);
  CHECK(innerSafe->property == "b");
  REQUIRE(firstAssertion);
  REQUIRE(cond);
  REQUIRE(cursiv::ast_cast<ast::Ident>(cond->thenValue));
  REQUIRE(cursiv::ast_cast<ast::Ident>(cond->elseValue));
  REQUIRE(ordinaryProperty);
  REQUIRE(!ordinaryProperty->safe);
  REQUIRE(!ordinaryIndex->safe);
  REQUIRE(!ordinaryIndex->fromEnd);
  REQUIRE(ordinary->call);
  CHECK(ordinary->call->name == "f");
  REQUIRE(spaced);
  REQUIRE(spaced->safe);
  for (const char* text :
       {"var x = a:b", "var x = a.?f()", "var x = a[?]", "var x = a[^]",
        "var x = a[^?1]", "var x = a.?", "var x = a::", "var x = a?[1]"}) {
    const auto result = language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace bicep_postfix
