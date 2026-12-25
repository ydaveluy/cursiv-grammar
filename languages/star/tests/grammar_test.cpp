// The smoke test of the language: build the container the way a workspace
// does, read the sample, and check the tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "star/CoreServices.hpp"
#include "star/ast.hpp"

namespace {

void check(const char* path) {
  const std::string text = cursiv::test::readFile(path);

  const auto language = cursiv::createLanguage<star::StarCoreServices,
                                               star::StarSharedCoreServices,
                                               star::install_core_module>();

  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text, path);

  const auto* const root = result.valueAs<star::ast::Doc>();
  REQUIRE(root != nullptr);

  const auto& doc = *root;
  CHECK(!doc.blocks.empty());
}

void the_examples_parse() {
  {
    const auto language = cursiv::createLanguage<star::StarCoreServices,
                                                 star::StarSharedCoreServices,
                                                 star::install_core_module>();
    // Inputs found by fuzzing that once broke the parser.
    for (const auto& file :
         std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
      cursiv::test::expectValidTree(
          *language.language.parser,
          cursiv::test::readFile(file.path().string()),
          file.path().filename().string());
  }
  for (const char* const path :
       {CURSIV_EXAMPLE_DIR "/atp.star", CURSIV_EXAMPLE_DIR "/example1.star",
        CURSIV_EXAMPLE_DIR "/example3.star",
        CURSIV_EXAMPLE_DIR "/example4.star", CURSIV_EXAMPLE_DIR "/hem.star",
        CURSIV_TEST_DIR "/coverage.star"}) {
    check(path);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("star_grammar_test");
}
