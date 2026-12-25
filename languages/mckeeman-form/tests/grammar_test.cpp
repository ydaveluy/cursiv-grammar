// The smoke test of the language: every document under example/ parses clean
// and builds a Document root.

#include <array>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "mckeemanform/CoreServices.hpp"
#include "mckeemanform/ast.hpp"
#include "native_cases.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<mckeemanform::MckeemanFormCoreServices,
                             mckeemanform::MckeemanFormSharedCoreServices,
                             mckeemanform::install_core_module>();

  static constexpr std::array<const char*, 4> kExamples = {
      CURSIV_EXAMPLE_DIR "/json.mckeemanform",
      CURSIV_EXAMPLE_DIR "/mckeeman.mckeemanform",
      CURSIV_EXAMPLE_DIR "/script.mckeemanform",
      CURSIV_TEST_DIR "/charclass.mckeemanform",
  };

  for (const char* const path : kExamples) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<mckeemanform::ast::Document>();
    REQUIRE(root != nullptr);

    const auto& document = *root;
    CHECK(!document.rules.empty());
  }

  checkNativeCases(language);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("mckeemanform_grammar_test");
}
