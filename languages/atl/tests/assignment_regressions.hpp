#pragma once

#include <initializer_list>
#include <string>
#include <string_view>

#include "atl/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"

namespace atl_assignment_regressions {

inline void run(const cursiv::Parser& parser) {
  namespace ast = atl::ast;
  // Classic ATL.tcs, Binding and BindingStat: isAssignment selects <:=;
  // <- is the ordinary binding. This is source syntax, not execution.
  const std::string source = R"ATL(module M;
create OUT:M from IN:M;
rule R {
  from s:IN!A
  to t:OUT!B (a <- s.a, b <:= s.b)
  do { t.a <- s.a; t.b <:= s.b; }
})ATL";
  const auto result = cursiv::test::expectCleanParse(parser, source);

  const auto* module = cursiv::ast_cast<ast::Module>(result.value);
  const auto* rule =
      module && module->elements.size() == 1
          ? cursiv::ast_cast<ast::MatchedRule>(module->elements[0])
          : nullptr;
  const auto* output =
      rule && rule->outPattern && rule->outPattern->elements.size() == 1
          ? rule->outPattern->elements[0]
          : nullptr;
  REQUIRE(output);
  REQUIRE(output->bindings.size() == 2);
  REQUIRE(rule->action);
  REQUIRE(rule->action->statements.size() == 2);
  const auto member = [](const ast::Expr* expression, std::string_view object,
                         std::string_view name, const cursiv::AstNode* parent) {
    const auto* access = cursiv::ast_cast<ast::MemberAccess>(expression);
    const auto* reference =
        access ? cursiv::ast_cast<ast::NameRef>(access->object) : nullptr;
    return access && reference && access->name == name &&
           reference->name == object && access->parent == parent &&
           reference->parent == access;
  };
  for (unsigned i = 0; i < 2; ++i) {
    const auto* binding = output->bindings[i];
    const auto* statement =
        cursiv::ast_cast<ast::BindStmt>(rule->action->statements[i]);
    const std::string_view name = i == 0 ? "a" : "b";
    const bool assignment = i == 1;
    REQUIRE(binding);
    CHECK(binding->name == name);
    CHECK(binding->isAssignment == assignment);
    CHECK(binding->parent == output);
    REQUIRE(member(binding->value, "s", name, binding));
    REQUIRE(statement);
    CHECK(statement->isAssignment == assignment);
    CHECK(statement->parent == rule->action);
    REQUIRE(member(statement->target, "t", name, statement));
    CHECK(member(statement->value, "s", name, statement));
  }

  const std::string prefix =
      "module M; create OUT:M from IN:M; rule R { from s:IN!A to t:OUT!B ";
  for (const char* op : {"<:", "<:==", "<=:"}) {
    const std::string binding = prefix + "(a " + op + " s.a) }";
    const std::string statement = prefix + "do { t.a " + op + " s.a; } }";
    for (const std::string* text : {&binding, &statement}) {
      const auto invalid = parser.parse(*text, cursiv::kNoCancel);
      CHECK(!invalid.accepted || invalid.cst().recovered() ||
            !invalid.diagnostics.empty());
    }
  }
}

}  // namespace atl_assignment_regressions
