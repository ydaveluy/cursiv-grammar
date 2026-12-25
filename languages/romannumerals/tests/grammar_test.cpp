
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "romannumerals/CoreServices.hpp"
#include "romannumerals/ast.hpp"
// The smoke test of the language: parse every document of example/ and check
// its root type.

#include <filesystem>
#include <string>

#include "cursiv/syntax-tree/AstNode.hpp"

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<romannumerals::RomannumeralsCoreServices,
                             romannumerals::RomannumeralsSharedCoreServices,
                             romannumerals::install_core_module>();
  for (const char* spelling :
       {"I", "IV", "IX", "MCMLXXII", "MMMMCMXCIX", "iv", "mcmxcix", "mIx", "N",
        "n", "MMXXVI", "DCCC", "XLII", "IIV", "IL", "NN", "NI"}) {
    const std::string source(spelling);
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* node =
        cursiv::ast_cast<romannumerals::ast::RomanNumeral>(result.value);

    REQUIRE(node);
    CHECK(node->text == source);
    REQUIRE(node->parent == nullptr);
    auto document = language.shared->documentFactory->fromString(
        source, "file:///audit.romannumerals", cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    const bool invalid =
        source == "IIV" || source == "IL" || source == "NN" || source == "NI";
    CHECK(diagnostics.empty() != invalid);
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<romannumerals::RomannumeralsCoreServices,
                             romannumerals::RomannumeralsSharedCoreServices,
                             romannumerals::install_core_module>();

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() ||
          entry.path().extension() != ".romannumerals")
        continue;
      const std::string path = entry.path().string();

      const std::string text = cursiv::test::readFile(path);
      CHECK(!text.empty());

      const cursiv::ParseResult result =
          cursiv::test::expectCleanParse(*language.language.parser, text, path);

      const auto* const root =
          result.valueAs<romannumerals::ast::RomanNumeral>();
      REQUIRE(root != nullptr);
      ++count;
    }
  }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("romannumerals_grammar_test");
}
