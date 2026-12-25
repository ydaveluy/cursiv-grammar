// The grammar end to end: every document of example/ parses clean -- no
// repair, and a Database at the root.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "metamath/CoreServices.hpp"
#include "metamath/ast.hpp"
#include "modern_cases.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<metamath::MetamathCoreServices,
                             metamath::MetamathSharedCoreServices,
                             metamath::install_core_module>();

  metamath_audit::modern_cases(language);

  const char* const files[] = {
      CURSIV_EXAMPLE_DIR "/example1.mm",
      CURSIV_EXAMPLE_DIR "/example2.mm",
      CURSIV_EXAMPLE_DIR "/miu.mm",
      CURSIV_TEST_DIR "/demo.mm",
  };

  for (const char* const path : files) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<metamath::ast::Database>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("metamath_grammar_test");
}
