// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "flowmatic/CoreServices.hpp"
#include "flowmatic/ast.hpp"
#include "native_cases.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<flowmatic::FlowmaticCoreServices,
                             flowmatic::FlowmaticSharedCoreServices,
                             flowmatic::install_core_module>();

  for (const bool closed : {false, true}) {
    const std::string source = closed ? "(1) STOP . (END)" : "(1) STOP .";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* program = result.valueAs<flowmatic::ast::Program>();

    REQUIRE(program);
    CHECK(program->hasEnd == closed);
  }

  int total = 0;
  native_regressions::run(language);
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".flowmatic")
        continue;
      const std::filesystem::path& file = entry.path();
      ++total;

      const std::string text = cursiv::test::readFile(file.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, file.filename().string());

      const auto* const root = result.valueAs<flowmatic::ast::Program>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("flowmatic_grammar_test");
}
