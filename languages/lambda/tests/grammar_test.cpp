// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "lambda/CoreServices.hpp"
#include "lambda/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<lambda::LambdaCoreServices,
                                               lambda::LambdaSharedCoreServices,
                                               lambda::install_core_module>();

  int total = 0;

  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    ++total;
    const std::filesystem::path path = entry.path();

    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    // The root is one of Variable, Function or Application -- whichever the
    // top-level term is -- so the test asks the family, not the exact class.
    const cursiv::AstNode* const root = result.value;
    CHECK(
        root != nullptr &&
        root->type->derivesFrom(&cursiv::kAstTypeTag<lambda::ast::Expression>));
  }

  for (const char* invalid : {"a\v", "a\f", "(a b) extra"}) {
    const auto result =
        language.language.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("lambda_grammar_test");
}
