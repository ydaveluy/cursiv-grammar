// The smoke test of the language: parse every document in `example/`, and
// fail on a recovered parse, a wrong root type, or a non-empty diagnostics
// list -- a converter that quietly refuses would otherwise pass.

#include <filesystem>
#include <string>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "qif/CoreServices.hpp"
#include "qif/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<qif::QifCoreServices, qif::QifSharedCoreServices,
                             qif::install_core_module>();

  qif_regressions(language.language);

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (entry.path().extension() != ".qif") continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<qif::ast::Document>();
      CHECK(root != nullptr);
    }
  }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("qif_grammar_test");
}
