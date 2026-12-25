// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "itn/CoreServices.hpp"
#include "itn/ast.hpp"
#include "native_regressions.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<itn::ItnCoreServices, itn::ItnSharedCoreServices,
                               itn::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "-123|+456|Paris|0|\n");

    const auto* route = audit_result.valueAs<itn::ast::Itinerary>();
    REQUIRE(route);
    REQUIRE(route->lines.size() == 1);
    CHECK(route->lines[0]->longitude == -123);
    CHECK(route->lines[0]->latitude == 456);
  }

  const auto language =
      cursiv::createLanguage<itn::ItnCoreServices, itn::ItnSharedCoreServices,
                             itn::install_core_module>();

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".itn")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<itn::ast::Itinerary>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  native_regressions::run();
  the_examples_parse();
  return cursiv::test::report("itn_grammar_test");
}
