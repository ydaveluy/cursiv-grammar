// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check each tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "jam/CoreServices.hpp"
#include "jam/ast.hpp"
#include "native_followup_cases.hpp"

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<jam::JamCoreServices, jam::JamSharedCoreServices,
                             jam::install_core_module>();
  jam_native_followup::run(language);

  int parsed = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".jam")
        continue;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<jam::ast::Jam>();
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
  return cursiv::test::report("jam_grammar_test");
}
