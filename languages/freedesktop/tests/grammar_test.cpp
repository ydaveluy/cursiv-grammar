#include "audit_regressions.hpp"
// The desktopentry grammar end to end: every document under example/ parses
// clean -- no repair, no diagnostic -- and builds a Document.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "desktopentry/CoreServices.hpp"
#include "desktopentry/ast.hpp"

namespace {

void check_file(const cursiv::Parser& parser,
                const std::filesystem::path& path) {
  const std::string text = cursiv::test::readFile(path.string());

  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(parser, text, path.filename().string());

  const auto* const root = result.valueAs<desktopentry::ast::Document>();
  CHECK(root != nullptr);
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<desktopentry::DesktopEntryCoreServices,
                               desktopentry::DesktopEntrySharedCoreServices,
                               desktopentry::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "# heading\n[Desktop Entry]\nName=001\n# between "
        "entries\nComment=#literal;with\\;semi;\n");

    bool found = false, raw = false;
    for (const auto* node : audit_result.nodes())
      if (const auto* e = cursiv::ast_cast<desktopentry::ast::Entry>(node)) {
        found = found || (e->key == "Name" && e->rawValue == "001");
        raw = raw ||
              (e->key == "Comment" && e->rawValue == "#literal;with\\;semi;");
      }
    REQUIRE(found);
    CHECK(raw);
  }

  const auto language =
      cursiv::createLanguage<desktopentry::DesktopEntryCoreServices,
                             desktopentry::DesktopEntrySharedCoreServices,
                             desktopentry::install_core_module>();

  audit_regressions::run(language.language);

  for (const char* source :
       {"[Other]\nName=App\n",
        "[Desktop Entry]\nName=App\n[Desktop Entry]\nName=Other\n",
        "[Desktop Entry]\nName=App\nName=Other\n",
        "[Desktop Entry]\nName[fr]=App\nName[fr]=Other\n",
        "[Desktop Entry]\nBad_Key=value\n",
        "[Desktop Entry]\nName=App\n[Équipe]\nName=Other\n"}) {
    CHECK(
        !cursiv::test::validationHelper(language.language, std::string(source))
             .diagnostics.empty());
  }
  CHECK(cursiv::test::validationHelper(
            language.language,
            "[Desktop Entry]\nName=App\nName[fr]=Appli\n"
            "[Desktop Action Open]\nName=Open\n")
            .diagnostics.empty());

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".desktop")
        continue;
      check_file(*language.language.parser, entry.path());
      ++count;
    }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("desktopentry_grammar_test");
}
