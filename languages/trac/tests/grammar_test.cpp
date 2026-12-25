// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check the tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_followup_cases.hpp"
#include "trac/CoreServices.hpp"
#include "trac/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<trac::TracCoreServices,
                                               trac::TracSharedCoreServices,
                                               trac::install_core_module>();
  trac_native_followup::run(language);

  int count = 0;

  for (const char* const dir : {CURSIV_EXAMPLES_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".trac")
        continue;
      ++count;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<trac::ast::Program>();
      CHECK(root != nullptr);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("trac_grammar_test");
}
