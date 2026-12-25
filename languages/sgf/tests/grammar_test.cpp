#include "audit_regressions.hpp"
#include "code_audit.hpp"
// The smoke test of the language: build the container the way a workspace
// does, read every sample, and check the tree.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "sgf/CoreServices.hpp"
#include "sgf/ast.hpp"

namespace {

void the_examples_parse() {
  static constexpr const char* kFiles[] = {
      CURSIV_EXAMPLE_DIR "/8718-KuroNeko-creedfoxx-chensicha.sgf",
      CURSIV_TEST_DIR "/properties.sgf",
  };

  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<sgf::SgfCoreServices, sgf::SgfSharedCoreServices,
                             sgf::install_core_module>();

  for (const char* path : kFiles) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<sgf::ast::Collection>();
    REQUIRE(root != nullptr);

    const auto& collection = *root;
    CHECK(!collection.trees.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  code_audit::run();
  the_examples_parse();
  return cursiv::test::report("sgf_grammar_test");
}
