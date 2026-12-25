

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "recfile/CoreServices.hpp"
#include "recfile/ast.hpp"
// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<recfile::RecfileCoreServices,
                             recfile::RecfileSharedCoreServices,
                             recfile::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "Name: Ada\n\nName: Bob\n");

    const auto* doc = r.valueAs<recfile::ast::Document>();
    REQUIRE(doc);
    REQUIRE(doc->entries.size() == 2);
    REQUIRE(std::holds_alternative<recfile::ast::Record*>(doc->entries[0]));
    CHECK(std::holds_alternative<recfile::ast::Record*>(doc->entries[1]));
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<recfile::RecfileCoreServices,
                             recfile::RecfileSharedCoreServices,
                             recfile::install_core_module>();

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".rec")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<recfile::ast::Document>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("recfile_grammar_test");
}
