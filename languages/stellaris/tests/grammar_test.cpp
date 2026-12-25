#include "audit_regressions.hpp"
#include "native_cases.hpp"
#include "parameter_regressions.hpp"
// The grammar of this language: every file under example/ and tests/
// parses clean and builds a Document root.

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "stellaris/CoreServices.hpp"
#include "stellaris/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<stellaris::StellarisCoreServices,
                             stellaris::StellarisSharedCoreServices,
                             stellaris::install_core_module>();

  native_regressions::run(language.language, *language.shared);
  parameter_regressions::run(language.language, *language.shared);

  std::vector<std::filesystem::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".stellaris")
        files.push_back(entry.path());
  std::sort(files.begin(), files.end());
  REQUIRE(!files.empty());

  for (const std::filesystem::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<stellaris::ast::Document>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("stellaris_grammar_test");
}
