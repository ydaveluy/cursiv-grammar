// The smoke test of the language: build the container the way a workspace
// does, and check that every document in example/ parses clean into a Program.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_cases.hpp"
#include "tiny/CoreServices.hpp"
#include "tiny/ast.hpp"

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;

  const auto language = cursiv::createLanguage<tiny::TinyCoreServices,
                                               tiny::TinySharedCoreServices,
                                               tiny::install_core_module>();

  audit_regressions::run(language.language, *language.shared);

  int parsed = 0;
  // lists.tiny lives beside this test, not in the corpus: it covers the
  // fused-sign integer terminal (`a - -5`), which no upstream example needs.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".tiny")
        continue;
      const fs::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<tiny::ast::Program>();
      REQUIRE(root != nullptr);

      ++parsed;
    }
  }

  CHECK(parsed != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("tiny_grammar_test");
}
