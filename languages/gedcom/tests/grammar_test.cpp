// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "gedcom/CoreServices.hpp"
#include "gedcom/ast.hpp"
#include "native_cases.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<gedcom::GedcomCoreServices,
                               gedcom::GedcomSharedCoreServices,
                               gedcom::install_core_module>();
    cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "0 HEAD\n1 NOTE caf\u00e9\n1 NOTE @I@\n0 TRLR\n");
  }

  const auto language = cursiv::createLanguage<gedcom::GedcomCoreServices,
                                               gedcom::GedcomSharedCoreServices,
                                               gedcom::install_core_module>();

  int total = 0;
  native_regressions::run(language);
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".ged")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<gedcom::ast::Document>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("gedcom_grammar_test");
}
