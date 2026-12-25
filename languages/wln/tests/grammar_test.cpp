// The smoke test of the language: parse every document in `example/` (the
// upstream corpus) and `tests/` (constructs the corpus does not reach),
// and fail on a recovered parse, a wrong root type, or a non-empty
// diagnostics list -- a converter that quietly refuses would otherwise
// pass.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_cases.hpp"
#include "wln/CoreServices.hpp"
#include "wln/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<wln::WlnCoreServices, wln::WlnSharedCoreServices,
                             wln::install_core_module>();

  native_regressions::run(language);
  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (entry.path().extension() != ".wln") continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<wln::ast::Document>();
      CHECK(root != nullptr);
    }
  }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("wln_grammar_test");
}
