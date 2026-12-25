// The smoke test of the language: parse every file in example/, and check each
// tree. Diagnostics are read too: a value converter that refuses leaves
// `recovered()` false, so the diagnostics list is the only place that shows it.

#include <filesystem>
#include <string>

#include "calculator/CoreServices.hpp"
#include "calculator/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<calculator::CalculatorCoreServices,
                             calculator::CalculatorSharedCoreServices,
                             calculator::install_core_module>();

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".calc")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<calculator::ast::Equation>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("calculator_grammar_test");
}
