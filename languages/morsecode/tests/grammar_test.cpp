

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "morsecode/CoreServices.hpp"
#include "morsecode/ast.hpp"
#include "table_regressions.hpp"
// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a Message at the root.

#include <filesystem>
#include <string>

#include "cursiv/syntax-tree/ParseResult.hpp"

namespace {

namespace fs = std::filesystem;

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<morsecode::MorsecodeCoreServices,
                             morsecode::MorsecodeSharedCoreServices,
                             morsecode::install_core_module>();
  {
    cursiv::test::expectCleanParse(*language.language.parser, ".");
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<morsecode::MorsecodeCoreServices,
                             morsecode::MorsecodeSharedCoreServices,
                             morsecode::install_core_module>();

  morse_table_regressions(language.language);
  int count = 0;
  for (const char* const dir :
       {CURSIV_EXAMPLE_DIR "/example", CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".morsecode")
        continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<morsecode::ast::Message>();
      CHECK(root != nullptr);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("morsecode_grammar_test");
}
