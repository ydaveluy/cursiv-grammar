// The smoke test of the language: parse every file of example/ and check each
// builds a clean Model.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "scotty/CoreServices.hpp"
#include "scotty/ast.hpp"

namespace {

void checkFile(
    const cursiv::CoreLanguage<scotty::ScottyCoreServices,
                               scotty::ScottySharedCoreServices>& language,
    const char* path) {
  const std::string text = cursiv::test::readFile(path);
  CHECK(!text.empty());

  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text, path);

  const auto* const root = result.valueAs<scotty::ast::Model>();
  CHECK(root != nullptr);
}

void prefix_ast_regression(const auto& language) {
  namespace ast = scotty::ast;
  const auto result = cursiv::test::expectCleanParse(
      *language.language.parser, "fun f x = + x 1\nn = -2.5\n* (f n) - 4 2\n");

  const auto* model = result.template valueAs<ast::Model>();
  REQUIRE(model);
  REQUIRE(model->statements.size() == 2);
  const auto* fn = cursiv::ast_cast<ast::FnDef>(model->statements[0]);
  const auto* var = cursiv::ast_cast<ast::VarAssign>(model->statements[1]);
  const auto* value =
      var ? cursiv::ast_cast<ast::NumberLiteral>(var->value) : nullptr;
  const auto* times = cursiv::ast_cast<ast::BinaryExpr>(model->result);
  const auto* call = times ? cursiv::ast_cast<ast::Call>(times->left) : nullptr;
  const auto* minus =
      times ? cursiv::ast_cast<ast::BinaryExpr>(times->right) : nullptr;
  REQUIRE(fn);
  CHECK(fn->name == "f");
  REQUIRE(fn->param);
  CHECK(fn->param->name == "x");
  REQUIRE(var);
  CHECK(var->name == "n");
  REQUIRE(value);
  REQUIRE(value->negative);
  CHECK(value->value == "2.5");
  REQUIRE(times);
  CHECK(times->op == ast::Operator::multiply);
  REQUIRE(call);
  CHECK(call->func.refText == "f");
  REQUIRE(minus);
  CHECK(minus->op == ast::Operator::subtract);
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<scotty::ScottyCoreServices,
                                               scotty::ScottySharedCoreServices,
                                               scotty::install_core_module>();

  prefix_ast_regression(language);
  for (const char* path : {CURSIV_EXAMPLE_1, CURSIV_EXAMPLE_2})
    checkFile(language, path);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("scotty_grammar_test");
}
