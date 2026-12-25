// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check the tree.

#include <filesystem>
#include <string>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "postalcode/CoreServices.hpp"
#include "postalcode/ast.hpp"

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<postalcode::PostalcodeCoreServices,
                             postalcode::PostalcodeSharedCoreServices,
                             postalcode::install_core_module>();

  int total = 0;
  postalcode_regressions(language.language);
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".postalcode")
        continue;
      const std::filesystem::path& file = entry.path();
      ++total;

      const std::string text = cursiv::test::readFile(file.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, file.filename().string());

      const auto* const root = result.valueAs<postalcode::ast::PostalCode>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("postalcode_grammar_test");
}
