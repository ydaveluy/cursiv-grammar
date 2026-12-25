#include "audit_regressions.hpp"
// The smoke test of the language: build the container the way a workspace
// does, read every sample under example/, and check each tree.

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "microc/CoreServices.hpp"
#include "microc/ast.hpp"

namespace {

void the_examples_parse() {
  std::vector<std::filesystem::path> files;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.is_regular_file()) files.push_back(entry.path());
  std::sort(files.begin(), files.end());
  REQUIRE(!files.empty());

  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language = cursiv::createLanguage<microc::MicrocCoreServices,
                                               microc::MicrocSharedCoreServices,
                                               microc::install_core_module>();
  audit_regressions::run(language.language, *language.shared);

  for (const std::filesystem::path& file : files) {
    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    const auto* const root = result.valueAs<microc::ast::Program>();
    REQUIRE(root != nullptr);

    const auto& program = *root;
    CHECK(!program.statements.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("microc_grammar_test");
}
