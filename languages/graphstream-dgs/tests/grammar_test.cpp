// The smoke test of the language: every document in example/ parses clean --
// no repair, no diagnostic -- and builds a Document at the root.

#include <filesystem>
#include <string>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "graphstreamdgs/CoreServices.hpp"
#include "graphstreamdgs/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<graphstreamdgs::GraphstreamDgsCoreServices,
                             graphstreamdgs::GraphstreamDgsSharedCoreServices,
                             graphstreamdgs::install_core_module>();

  cursiv::test::expectCleanParse(*language.language.parser,
                                 "DGS004\ng 0 0\nan A att:[foo:1,]\n");
  const auto invalidMap = language.language.parser->parse(
      "DGS004\ng 0 0\nan A att:[,]\n", cursiv::kNoCancel);
  CHECK(!invalidMap.accepted || invalidMap.cst().recovered() ||
        !invalidMap.diagnostics.empty());
  dgs_regressions();

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".dgs")
        continue;
      ++count;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<graphstreamdgs::ast::Document>();
      CHECK(root != nullptr);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("graphstreamdgs_grammar_test");
}
