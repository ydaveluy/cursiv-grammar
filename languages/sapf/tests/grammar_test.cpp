#include "binding_cases.hpp"
#include "native_regressions.hpp"
// The grammar's smoke test: every document under example/ parses clean (no
// repair) and builds a File root.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "sapf/CoreServices.hpp"
#include "sapf/ast.hpp"

namespace {

constexpr const char* kExamples[] = {
    CURSIV_EXAMPLE_DIR "/example1.sapf",
    CURSIV_EXAMPLE_DIR "/example6.sapf",
    CURSIV_EXAMPLE_DIR "/example9.sapf",
    CURSIV_EXAMPLE_DIR "/example10.sapf",
    CURSIV_EXAMPLE_DIR "/example14.sapf",
    CURSIV_EXAMPLE_DIR "/example17.sapf",
    CURSIV_EXAMPLE_DIR "/example25.sapf",
    CURSIV_EXAMPLE_DIR "/example27.sapf",
    CURSIV_EXAMPLE_DIR "/example28.sapf",
    CURSIV_TEST_DIR "/extras.sapf",
    CURSIV_EXAMPLE_DIR "/studio-patches.sapf",
};

void the_examples_parse() {
  const auto language = cursiv::createLanguage<sapf::SapfCoreServices,
                                               sapf::SapfSharedCoreServices,
                                               sapf::install_core_module>();

  sapf_native_regressions(language);
  sapf_bindings::run(language.language);

  for (const char* const path : kExamples) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<sapf::ast::File>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("sapf_grammar_test");
}
