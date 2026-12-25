#include "audit_regressions.hpp"
#include "native_conformance.hpp"
// The smoke test of the language: build the container the way a workspace
// does, and check that every document under example/ parses clean into a
// Semver.

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "semver/CoreServices.hpp"
#include "semver/ast.hpp"

namespace {

void the_examples_parse() {
  std::vector<std::filesystem::path> examples;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".semver")
        examples.push_back(entry.path());
  std::ranges::sort(examples);
  REQUIRE(!examples.empty());

  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language = cursiv::createLanguage<semver::SemverCoreServices,
                                               semver::SemverSharedCoreServices,
                                               semver::install_core_module>();

  for (const std::filesystem::path& example : examples) {
    const std::string path = example.string();

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<semver::ast::Semver>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  native_conformance::run();
  the_examples_parse();
  return cursiv::test::report("semver_grammar_test");
}
