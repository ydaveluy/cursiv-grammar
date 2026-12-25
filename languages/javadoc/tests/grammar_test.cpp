// The smoke test of the language: every sample under example/ parses clean,
// with no diagnostic and no repair, and builds a Documentation root.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "javadoc/CoreServices.hpp"
#include "javadoc/ast.hpp"
#include "native_followup_cases.hpp"
#include "nested_tests.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<javadoc::JavadocCoreServices,
                             javadoc::JavadocSharedCoreServices,
                             javadoc::install_core_module>();

  javadoc_native_followup::run(language);
  javadoc_nested::run(language);

  int checked = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (entry.path().extension() != ".javadoc") continue;

      const std::string text = cursiv::test::readFile(entry.path().string());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<javadoc::ast::Documentation>();
      REQUIRE(root != nullptr);

      ++checked;
    }
  }
  CHECK(checked != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("javadoc_grammar_test");
}
