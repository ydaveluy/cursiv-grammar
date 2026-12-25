#include "value_regressions.hpp"
// The smoke test of the language: parse every file in example/, fail on a
// recovered parse or the wrong root type.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "tsv/CoreServices.hpp"
#include "tsv/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<tsv::TsvCoreServices, tsv::TsvSharedCoreServices,
                             tsv::install_core_module>();

  value_regressions::run(language);

  std::vector<std::filesystem::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".tsv")
        files.push_back(entry.path());
  REQUIRE(!files.empty());

  for (const std::filesystem::path& file : files) {
    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    const auto* const root = result.valueAs<tsv::ast::Document>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("tsv_grammar_test");
}
