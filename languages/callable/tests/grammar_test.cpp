// The smoke test of the language: parse every file under example/, the way a
// workspace would, and check each tree.

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "callable/CoreServices.hpp"
#include "callable/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<callable::CallableCoreServices,
                             callable::CallableSharedCoreServices,
                             callable::install_core_module>();

  std::vector<std::filesystem::path> examples;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".callable")
        examples.push_back(entry.path());
  std::sort(examples.begin(), examples.end());
  REQUIRE(!examples.empty());

  for (const std::filesystem::path& path : examples) {
    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<callable::ast::Program>();
    REQUIRE(root != nullptr);

    const auto& program = *root;
    CHECK(!program.lines.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("callable_grammar_test");
}
