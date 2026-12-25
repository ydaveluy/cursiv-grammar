// The smoke test of the language: build the container the way a workspace
// does, parse every file under example/ and tests/, and check the tree.

#include <filesystem>
#include <string>

#include "aterm/CoreServices.hpp"
#include "aterm/Value.hpp"
#include "aterm/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<aterm::AtermCoreServices,
                                               aterm::AtermSharedCoreServices,
                                               aterm::install_core_module>();

  {
    const std::string source = R"at("a\n\"b\q"(1,-2,.5){[x,y]}:kind?)at";
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* doc = parsed.valueAs<aterm::ast::Doc>();
    const auto* fun =
        doc ? cursiv::ast_cast<aterm::ast::Function>(doc->term) : nullptr;

    REQUIRE(fun);
    REQUIRE(aterm::quoted(*fun));
    CHECK(aterm::function_name(*fun) == "a\n\"bq");
    REQUIRE(fun->args.size() == 3);
    REQUIRE(fun->annotations.size() == 1);
    REQUIRE(fun->typeAnnotation);
    const auto* type =
        cursiv::ast_cast<aterm::ast::Function>(fun->typeAnnotation);
    REQUIRE(type);
    CHECK(type->afun == "kind");
    REQUIRE(type->resultAnnotation);
    CHECK(!fun->resultAnnotation);
  }
  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".aterm")
        continue;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<aterm::ast::Doc>();
      REQUIRE(root != nullptr);

      ++count;
    }
  }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("aterm_grammar_test");
}
