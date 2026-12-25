#include "audit_regressions.hpp"
// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check each tree.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "sieve/CoreServices.hpp"
#include "sieve/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<sieve::SieveCoreServices,
                                               sieve::SieveSharedCoreServices,
                                               sieve::install_core_module>();

  std::vector<std::filesystem::path> documents;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".sieve")
        documents.push_back(entry.path());
  REQUIRE(!documents.empty());

  for (const std::filesystem::path& path : documents) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<sieve::ast::Script>();
    REQUIRE(root != nullptr);

    const auto& script = *root;
    CHECK(!script.commands.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("sieve_grammar_test");
}
