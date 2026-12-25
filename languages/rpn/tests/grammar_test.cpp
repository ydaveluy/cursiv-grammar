#include "audit_regressions.hpp"
// The smoke test of the language: build the container the way a workspace
// does, and check that every document under example/ parses clean into an
// Expression.

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "rpn/CoreServices.hpp"
#include "rpn/ast.hpp"

namespace {

void the_examples_parse() {
  std::vector<std::filesystem::path> examples;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".rpn")
        examples.push_back(entry.path());
  std::ranges::sort(examples);
  REQUIRE(!examples.empty());

  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<rpn::RpnCoreServices, rpn::RpnSharedCoreServices,
                             rpn::install_core_module>();
  audit_regressions::run(language.language);

  for (const std::filesystem::path& example : examples) {
    const std::string path = example.string();

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<rpn::ast::Expression>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("rpn_grammar_test");
}
