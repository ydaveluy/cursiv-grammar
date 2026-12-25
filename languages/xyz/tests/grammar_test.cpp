#include "audit_regressions.hpp"
#include "native_regressions.hpp"
// The smoke test of the language: build the container the way a workspace
// does, read every sample, and check each tree.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "xyz/CoreServices.hpp"
#include "xyz/ast.hpp"

namespace {

void the_examples_parse() {
  static constexpr const char* kSamples[] = {"big.xyz", "example1.xyz",
                                             "example2.xyz", "methane.xyz",
                                             "multiple2.xyz"};

  const auto language =
      cursiv::createLanguage<xyz::XyzCoreServices, xyz::XyzSharedCoreServices,
                             xyz::install_core_module>();

  native_regressions::run(language.language);

  for (const char* name : kSamples) {
    std::string text =
        cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/" + name);
    if (text.empty())
      text = cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/" + name);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, name);

    const auto* const root = result.valueAs<xyz::ast::Document>();
    REQUIRE(root != nullptr);

    const auto& document = *root;
    REQUIRE(document.frames.size() ==
            (std::string_view(name) == "multiple2.xyz" ? 9u : 1u));
    CHECK(!document.frames[0]->atoms.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("xyz_grammar_test");
}
