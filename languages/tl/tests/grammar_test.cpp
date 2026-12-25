#include "audit_regressions.hpp"
// The smoke test of the language: build the container the way a workspace
// does, read every document under tests/ (the upstream corpus is empty),
// and check each tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "tl/CoreServices.hpp"
#include "tl/ast.hpp"

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<tl::TlCoreServices, tl::TlSharedCoreServices,
                             tl::install_core_module>();

  int count = 0;
  for (const std::filesystem::directory_entry& entry :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR)) {
    if (!entry.is_regular_file() || entry.path().extension() != ".tl") continue;
    ++count;
    const std::string path = entry.path().string();

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<tl::ast::Formula>();
    CHECK(root != nullptr);
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("tl_grammar_test");
}
