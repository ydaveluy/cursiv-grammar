// The smoke test of the language: parse every example, fail on a recovered
// parse or a wrong root type.

#include <string>

#include "blueprint/CoreServices.hpp"
#include "blueprint/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"

int main(int argc, char** argv) {
  cursiv::test::countExpectations();

  const auto language =
      cursiv::createLanguage<blueprint::BlueprintCoreServices,
                             blueprint::BlueprintSharedCoreServices,
                             blueprint::install_core_module>();

  for (int i = 1; i < argc; ++i) {
    const char* const path = argv[i];

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<blueprint::ast::Document>();
    CHECK(root != nullptr);
  }

  return cursiv::test::report("blueprint_grammar_test");
}
