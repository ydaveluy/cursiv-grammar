// The smoke test of the language: build the container the way a workspace
// does, read every document under example/, and check each tree.

#include <filesystem>
#include <string>
#include <vector>

#include "abnf/CoreServices.hpp"
#include "abnf/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_regressions.hpp"

namespace {

void the_examples_parse() {
  std::vector<std::filesystem::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.path().extension() == ".abnf") files.push_back(entry.path());
  REQUIRE(!files.empty());

  const auto language = cursiv::createLanguage<abnf::AbnfCoreServices,
                                               abnf::AbnfSharedCoreServices,
                                               abnf::install_core_module>();

  native_regressions(language.language);

  for (const std::filesystem::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<abnf::ast::Rulelist>();
    REQUIRE(root != nullptr);

    const auto& rulelist = *root;
    CHECK(!rulelist.rules.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("abnf_grammar_test");
}
