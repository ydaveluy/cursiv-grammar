#include "audit_regressions.hpp"
#include "native_followup_cases.hpp"
// The smoke test of the language: parse every file under example/ (the
// upstream corpus) and tests/ (constructs the corpus does not reach), the
// way a workspace would, and check the tree.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "trapc/CoreServices.hpp"
#include "trapc/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<trapc::TrapcCoreServices,
                                               trapc::TrapcSharedCoreServices,
                                               trapc::install_core_module>();
  trapc_followup::run(language);

  std::vector<std::filesystem::path> examples;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.is_regular_file()) examples.push_back(entry.path());
  for (const auto& entry : std::filesystem::directory_iterator(CURSIV_TEST_DIR))
    if (entry.is_regular_file() && entry.path().extension() == ".tc")
      examples.push_back(entry.path());

  REQUIRE(!examples.empty());

  for (const std::filesystem::path& path : examples) {
    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<trapc::ast::TranslationUnit>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("trapc_grammar_test");
}
