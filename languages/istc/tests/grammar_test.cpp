// The smoke test of the language: build the container the way a workspace
// does, parse every file under example/, and check the tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/workspace/Document.hpp"
#include "istc/CoreServices.hpp"
#include "istc/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<istc::IstcCoreServices,
                                               istc::IstcSharedCoreServices,
                                               istc::install_core_module>();

  // Independent examples from ISO 21047:2009, clauses 4.1 and Annex A.
  for (const auto source :
       {"ISTC 0A9-2002-12B4A105-7", "ISTC 0A9 2002 1223F332 0",
        "ISTC 0A920021223F3320", "ISTC  0A9  2002  1223F332  0",
        "ISTC A02-2009-000004BE-A"}) {
    auto result = cursiv::test::validationHelper(language.language, source);
    REQUIRE(result.document->parseResult.accepted);
    REQUIRE(!result.document->parseResult.cst().recovered());
    CHECK(result.diagnostics.empty());
    result.dispose();
  }
  {
    const auto result = language.language.parser->parse("ISTC 0A920021223F3320",
                                                        cursiv::kNoCancel);
    const auto* code = result.valueAs<istc::ast::Istc>();
    REQUIRE(code);
    CHECK(code->registration == "0A9");
    CHECK(code->year == "2002");
    CHECK(code->work == "1223F332");
    CHECK(code->check == "0");
  }
  for (const auto source :
       {"ISTC 0A9-2002-12B4A105-8", "ISTC 0A9-20A2-12B4A105-7"}) {
    auto result = cursiv::test::validationHelper(language.language, source);
    REQUIRE(result.document->parseResult.accepted);
    REQUIRE(!result.document->parseResult.cst().recovered());
    REQUIRE(!result.diagnostics.empty());
    result.dispose();
  }
  for (const auto source :
       {"ISTC A0\t2-2009-000004BE-A", "ISTC A02-20\n09-000004BE-A",
        "ISTC A02-2009-0000\t04BE-A"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".istc")
        continue;
      const std::string path = entry.path().string();

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<istc::ast::Istc>();
      REQUIRE(root != nullptr);

      const auto& node = *root;
      REQUIRE(node.registration.size() == 3);
      REQUIRE(node.year.size() == 4);
      REQUIRE(node.work.size() == 8);
      REQUIRE(node.check.size() == 1);

      ++count;
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("istc_grammar_test");
}
