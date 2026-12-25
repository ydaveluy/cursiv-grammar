// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_followup_cases.hpp"
#include "tinybasic/CoreServices.hpp"
#include "tinybasic/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<tinybasic::TinybasicCoreServices,
                             tinybasic::TinybasicSharedCoreServices,
                             tinybasic::install_core_module>();
  tinybasic_native_followup::run(language);

  int total = 0;

  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    const std::filesystem::path& file = entry.path();
    ++total;

    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    const auto* const root = result.valueAs<tinybasic::ast::Program>();
    CHECK(root != nullptr);
  }

  REQUIRE(total != 0);

  // coverage.tinybasic: my own document, exercising constructs example1
  // does not. Never counted in `total`: only example/ is the upstream
  // corpus.
  int testDocs = 0;
  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".tinybasic")
      continue;
    const std::filesystem::path& file = entry.path();
    ++testDocs;

    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    const auto* const root = result.valueAs<tinybasic::ast::Program>();
    CHECK(root != nullptr);
  }
  CHECK(testDocs != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("tinybasic_grammar_test");
}
