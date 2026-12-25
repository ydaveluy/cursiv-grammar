#include "audit_regressions.hpp"
// The smoke test of the language: parse every document under example/, the way
// a workspace does, and check the tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "upnp/CoreServices.hpp"
#include "upnp/ast.hpp"

namespace {

// Parses every `.upnp` file of `dir` and returns how many there are.
int checkDir(const cursiv::CoreLanguage<upnp::UpnpCoreServices,
                                        upnp::UpnpSharedCoreServices>& language,
             const char* dir) {
  int count = 0;
  for (const auto& entry : std::filesystem::directory_iterator(dir)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".upnp")
      continue;
    ++count;

    const std::string text = cursiv::test::readFile(entry.path().string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());
    CHECK(result.valueAs<upnp::ast::SearchCrit>() != nullptr);
  }
  return count;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<upnp::UpnpCoreServices,
                                               upnp::UpnpSharedCoreServices,
                                               upnp::install_core_module>();

  CHECK(checkDir(language, CURSIV_EXAMPLE_DIR) != 0);

  // wildcard.upnp, existence.upnp, operators.upnp: this port's own, not
  // part of the upstream corpus.
  CHECK(checkDir(language, CURSIV_TEST_DIR) != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("upnp_grammar_test");
}
