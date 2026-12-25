// The muparser grammar end to end: every example parses clean, and the two
// shapes easy to get wrong are pinned -- `^` against unary minus, and the
// ternary's right-associative chaining.

#include <memory>
#include <string_view>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "muparser/ast.hpp"
#include "muparser/generated/Muparser/Module.hpp"

namespace {

namespace ast = muparser::ast;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      muparser::generated::Muparser::createParser();
  return *p;
}

template <class T>
T* as(cursiv::AstNode* n) {
  return (n != nullptr && n->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<T*>(n)
             : nullptr;
}

const char* const kExamples[] = {
    "example1.muparser",
};

void every_example_parses_clean() {
  for (const char* const name : kExamples) {
    const std::string text =
        cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/" + name);
    CHECK(!text.empty());
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(engine(), text);

    ast::Program* const root = as<ast::Program>(r.value);
    CHECK(root != nullptr && !root->exprs.empty());
  }
}

// The corpus example never exercises assignment, equality, `&&`/`||`,
// `<=`/`>=`/`<`, or a bare variable reference: constructs.muparser does.
void own_constructs_parse_clean() {
  const std::string text = cursiv::test::readFile(std::string(CURSIV_TEST_DIR) +
                                                  "/constructs.muparser");
  CHECK(!text.empty());
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(engine(), text);

  ast::Program* const root = as<ast::Program>(r.value);
  CHECK(root != nullptr && !root->exprs.empty());
}

// `^` binds tighter than unary minus, which itself binds tighter than
// `*`/`/`: `-2^2` is `-(2^2)`, not `(-2)^2`.
void pow_against_unary() {
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(engine(), "-2^2\n");

  ast::Program* const root = as<ast::Program>(r.value);
  REQUIRE(root != nullptr && root->exprs.size() == 1);
  ast::UnaryExpr* const neg = as<ast::UnaryExpr>(root->exprs[0]);
  REQUIRE(neg != nullptr);
  ast::BinaryExpr* const pow = as<ast::BinaryExpr>(neg->operand);
  CHECK(pow != nullptr && pow->op == ast::Operator::pow);
}

// The `? :` in the else branch chains right: `a?b:c?d:e` is `a?b:(c?d:e)`.
void ternary_chains_right() {
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(engine(), "1?2:0?3:4\n");

  ast::Program* const root = as<ast::Program>(r.value);
  REQUIRE(root != nullptr && root->exprs.size() == 1);
  ast::CondExpr* const outer = as<ast::CondExpr>(root->exprs[0]);
  REQUIRE(outer != nullptr);
  CHECK(as<ast::NumberLiteral>(outer->thenValue) != nullptr);
  ast::CondExpr* const inner = as<ast::CondExpr>(outer->elseValue);
  CHECK(inner != nullptr);
}

// FUNCTION takes exactly one argument, FUNCTIONMULTI one or more; both build
// the same node.
void function_calls_both_arities() {
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(engine(), "sin(1)\n");

  ast::Program* const root = as<ast::Program>(r.value);
  CHECK(root != nullptr && root->exprs.size() == 1);
  if (root != nullptr && !root->exprs.empty()) {
    ast::FunctionCall* const call = as<ast::FunctionCall>(root->exprs[0]);
    CHECK(call != nullptr && call->name == "sin" && call->args.size() == 1);
  }

  const cursiv::ParseResult r2 =
      cursiv::test::expectCleanParse(engine(), "max(1,2,3)\n");

  ast::Program* const root2 = as<ast::Program>(r2.value);
  CHECK(root2 != nullptr && root2->exprs.size() == 1);
  if (root2 != nullptr && !root2->exprs.empty()) {
    ast::FunctionCall* const call = as<ast::FunctionCall>(root2->exprs[0]);
    CHECK(call != nullptr && call->name == "max" && call->args.size() == 3);
  }
}

// An assignment reads as a primary, reachable anywhere an operand is, not
// only at the top of an expression.
void assignment_inside_a_call() {
  cursiv::test::expectCleanParse(engine(), "sin(x=1)\n");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  muparser_regressions();
  every_example_parses_clean();
  own_constructs_parse_clean();
  pow_against_unary();
  ternary_chains_right();
  function_calls_both_arities();
  assignment_inside_a_call();
  return cursiv::test::report("muparser_grammar_test");
}
