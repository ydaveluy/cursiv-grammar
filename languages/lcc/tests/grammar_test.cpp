#include "audit_regressions.hpp"
// The smoke test of the language: build the container the way a workspace
// does, read every document in example/, and check each tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "lcc/CoreServices.hpp"
#include "lcc/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<lcc::LccCoreServices, lcc::LccSharedCoreServices,
                             lcc::install_core_module>();

  audit_regressions::run(language.language);

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".lcc")
        continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<lcc::ast::CallNumber>();
      CHECK(root != nullptr);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("lcc_grammar_test");
}
