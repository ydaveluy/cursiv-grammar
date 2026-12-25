// The cayenne conformance suite: every document under tests/ and example/
// must parse without recovery and root an Expr.

#include <filesystem>
#include <string>

#include "cayenne/CoreServices.hpp"
#include "cayenne/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace fs = std::filesystem;

void check(const fs::path& file) {
  const std::string text = cursiv::test::readFile(file.string());
  CHECK(!text.empty());

  const auto language =
      cursiv::createLanguage<cayenne::CayenneCoreServices,
                             cayenne::CayenneSharedCoreServices,
                             cayenne::install_core_module>();

  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, file.filename().string());

  const cursiv::AstNode* const root = result.value;
  REQUIRE(root != nullptr);
  CHECK(root->type->derivesFrom(&cursiv::kAstTypeTag<cayenne::ast::Expr>));
}

void the_examples_parse() {
  {
    const auto language =
        cursiv::createLanguage<cayenne::CayenneCoreServices,
                               cayenne::CayenneSharedCoreServices,
                               cayenne::install_core_module>();
    // Inputs found by fuzzing that once broke the parser.
    for (const auto& file :
         std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
      cursiv::test::expectValidTree(
          *language.language.parser,
          cursiv::test::readFile(file.path().string()),
          file.path().filename().string());
  }

  int count = 0;
  for (const char* dir : {CURSIV_TEST_DIR, CURSIV_EXAMPLE_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".cayenne")
        continue;
      ++count;
      check(entry.path());
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("cayenne_grammar_test");
}
