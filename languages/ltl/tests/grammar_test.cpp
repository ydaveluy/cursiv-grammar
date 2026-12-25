// The smoke test of the language: every file under example/ parses cleanly and
// builds a Proposition.

#include <filesystem>
#include <string>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "ltl/CoreServices.hpp"
#include "ltl/ast.hpp"

namespace {

// UNTIL/WEAK/RELEASE bind tighter than AND/OR/ARROW: `a U b∧c` is
// `(a U b)∧c`, `a∧b U c` is `a∧(b U c)`.
void check_until_and_precedence(ltl::LtlCoreServices& language) {
  const cursiv::ParseResult r1 = language.parser->parse(
      "a U b\xe2\x88\xa7"
      "c",
      cursiv::kNoCancel);
  const auto* top1 = cursiv::ast_cast<ltl::ast::BinaryExpr>(r1.value);
  REQUIRE(top1 != nullptr);
  CHECK(top1->op == ltl::ast::BinaryOp::land);
  const auto* left1 = cursiv::ast_cast<ltl::ast::BinaryExpr>(top1->left);
  REQUIRE(left1 != nullptr);
  CHECK(left1->op == ltl::ast::BinaryOp::until);

  const cursiv::ParseResult r2 = language.parser->parse(
      "a\xe2\x88\xa7"
      "b U c",
      cursiv::kNoCancel);
  const auto* top2 = cursiv::ast_cast<ltl::ast::BinaryExpr>(r2.value);
  REQUIRE(top2 != nullptr);
  CHECK(top2->op == ltl::ast::BinaryOp::land);
  const auto* right2 = cursiv::ast_cast<ltl::ast::BinaryExpr>(top2->right);
  REQUIRE(right2 != nullptr);
  CHECK(right2->op == ltl::ast::BinaryOp::until);
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<ltl::LtlCoreServices, ltl::LtlSharedCoreServices,
                             ltl::install_core_module>();

  ltl_regressions(language.language);

  check_until_and_precedence(language.language);

  int checked = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".ltl")
        continue;
      const std::filesystem::path path = entry.path();
      const std::string name = path.filename().string();
      ++checked;

      const std::string text = cursiv::test::readFile(path.string());
      const cursiv::ParseResult result =
          cursiv::test::expectCleanParse(*language.language.parser, text, name);

      CHECK(cursiv::ast_cast<ltl::ast::Proposition>(result.value) != nullptr);
    }
  }

  CHECK(checked != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("ltl_grammar_test");
}
