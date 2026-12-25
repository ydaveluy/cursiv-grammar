#include "code_audit.hpp"
// The smoke test of the language: build the container the way a workspace
// does, and check that every document under example/ parses clean into a Fen.

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "fen/CoreServices.hpp"
#include "fen/ast.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<fen::FenCoreServices, fen::FenSharedCoreServices,
                               fen::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "8/8/8/8/8/8/8/8 w KK - 0 1");

    const auto* fen = audit_result.valueAs<fen::ast::Fen>();
    REQUIRE(fen);
    CHECK(fen->castling == "KK");
    const auto checked = cursiv::test::validationHelper(
        audit_language.language, "8/8/8/8/8/8/8/8 w KK - 0 1");
    REQUIRE(checked.diagnostics.size() == 1);
    CHECK(checked.diagnostics[0].message.find("repeated") != std::string::npos);
  }

  {
    const auto language =
        cursiv::createLanguage<fen::FenCoreServices, fen::FenSharedCoreServices,
                               fen::install_core_module>();
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, "8/8/8/8/8/8/8/8 w - - +0 -0");
    const auto* value = parsed.valueAs<fen::ast::Fen>();
    const auto checked = cursiv::test::validationHelper(
        language.language, "8/8/8/8/8/8/8/8 w - - +0 -0");

    REQUIRE(value);
    CHECK(value->halfmoveClock == "+0");
    CHECK(value->fullmoveClock == "-0");
    CHECK(checked.diagnostics.empty());
  }

  std::vector<std::filesystem::path> examples;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".fen")
        examples.push_back(entry.path());
  std::ranges::sort(examples);
  REQUIRE(!examples.empty());

  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<fen::FenCoreServices, fen::FenSharedCoreServices,
                             fen::install_core_module>();

  for (const std::filesystem::path& example : examples) {
    const std::string path = example.string();

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<fen::ast::Fen>();
    REQUIRE(root != nullptr);

    const auto& record = *root;
    CHECK(record.placement != nullptr && record.placement->ranks.size() == 8);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  code_audit::run();
  the_examples_parse();
  return cursiv::test::report("fen_grammar_test");
}
