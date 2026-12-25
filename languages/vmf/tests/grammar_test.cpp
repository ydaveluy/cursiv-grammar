#include "audit_regressions.hpp"
// The smoke test of the language: parse every file in example/ and tests/,
// and check each tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "physical_line_cases.hpp"
#include "vmf/CoreServices.hpp"
#include "vmf/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<vmf::VmfCoreServices, vmf::VmfSharedCoreServices,
                             vmf::install_core_module>();
  audit_regressions::run(language.language, *language.shared);
  physical_line_cases::run(language.language);

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".vmf")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<vmf::ast::Document>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("vmf_grammar_test");
}
