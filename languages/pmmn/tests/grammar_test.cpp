// The smoke test of the language: parse every document under tests/ and
// example/ and check its tree.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "pmmn/CoreServices.hpp"
#include "pmmn/ast.hpp"

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language = cursiv::createLanguage<pmmn::PmmnCoreServices,
                                               pmmn::PmmnSharedCoreServices,
                                               pmmn::install_core_module>();

  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "/* head */inc(1);if /* gap */(dec(2000000000)){dec(1);}");
    const auto* p = r.valueAs<pmmn::ast::Program>();
    const auto* inc = p && p->commands.size() == 2
                          ? cursiv::ast_cast<pmmn::ast::Inc>(p->commands[0])
                          : nullptr;
    const auto* cond = p && p->commands.size() == 2
                           ? cursiv::ast_cast<pmmn::ast::If>(p->commands[1])
                           : nullptr;

    REQUIRE(inc);
    CHECK(inc->counter == 1);
    REQUIRE(cond);
    REQUIRE(cond->test);
    CHECK(cond->test->counter == 2000000000ULL);
  }
  for (const auto source :
       {"inc(2000000000);", "dec(0000000000000000000000000000000000001);"}) {
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  for (const auto source :
       {"inc(2000000001);", "if(dec(2000000001)){inc(0);}"}) {
    CHECK(!cursiv::test::validationHelper(language.language, source)
               .diagnostics.empty());
  }

  std::vector<std::filesystem::path> files;
  for (const char* dir : {CURSIV_TEST_DIR, CURSIV_EXAMPLE_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".pmmn")
        files.push_back(entry.path());
  REQUIRE(!files.empty());

  for (const std::filesystem::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<pmmn::ast::Program>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("pmmn_grammar_test");
}
