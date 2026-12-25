// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "arithmetic/CoreServices.hpp"
#include "arithmetic/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<arithmetic::ArithmeticCoreServices,
                             arithmetic::ArithmeticSharedCoreServices,
                             arithmetic::install_core_module>();

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".arithmetic")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<arithmetic::ast::File>();
      CHECK(root != nullptr);
    }
  }

  REQUIRE(total != 0);

  // `^` is right-associative: `2^3^2` is `2^(3^2)`, not `(2^3)^2`.
  {
    const cursiv::ParseResult result =
        language.language.parser->parse("2^3^2=1", cursiv::kNoCancel);
    const auto* const file =
        static_cast<const arithmetic::ast::File*>(result.value);
    REQUIRE(file != nullptr);
    REQUIRE(file->equations.size() == 1);
    const auto* const outer =
        static_cast<const arithmetic::ast::BinaryExpression*>(
            file->equations[0]->left);
    const auto* const rightOperand =
        static_cast<const arithmetic::ast::BinaryExpression*>(outer->right);
    CHECK(outer->op == arithmetic::ast::Operator::exponent);
    REQUIRE(rightOperand->type ==
            &cursiv::kAstTypeTag<arithmetic::ast::BinaryExpression>);
    CHECK(rightOperand->op == arithmetic::ast::Operator::exponent);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("arithmetic_grammar_test");
}
