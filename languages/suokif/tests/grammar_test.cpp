// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_regressions.hpp"
#include "suokif/CoreServices.hpp"
#include "suokif/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<suokif::SuokifCoreServices,
                                               suokif::SuokifSharedCoreServices,
                                               suokif::install_core_module>();

  int total = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".kif")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<suokif::ast::Document>();
      CHECK(root != nullptr);
    }
  }
  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  native_regressions::run();
  the_examples_parse();
  return cursiv::test::report("suokif_grammar_test");
}
