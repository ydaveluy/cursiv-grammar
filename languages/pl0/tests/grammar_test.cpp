// The smoke test of the language: build the container the way a workspace
// does, read every document of example/, and check each tree.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "pl0/CoreServices.hpp"
#include "pl0/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<pl0::Pl0CoreServices, pl0::Pl0SharedCoreServices,
                             pl0::install_core_module>();

  for (const auto source : {"VAR BEGIN;.", "CONST IF=1;.", "PROCEDURE CALL; ;.",
                            "VAR a,b;a:=a+-b.", "VAR a,b;a:=a*-b."}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  {
    const std::string digits(80, '9');
    const std::string text = "CONST huge=" + digits + "; !" + digits + ".";
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* p = r.valueAs<pl0::ast::Program>();
    const auto* print =
        p && p->block ? cursiv::ast_cast<pl0::ast::PrintStmt>(p->block->body)
                      : nullptr;
    const auto* number =
        print ? cursiv::ast_cast<pl0::ast::NumberExpr>(print->value) : nullptr;

    REQUIRE(p);
    REQUIRE(p->block->consts.size() == 1);
    CHECK(p->block->consts[0]->value == digits);
    REQUIRE(number);
    CHECK(number->value == digits);
  }

  static constexpr const char* kExamples[] = {
      CURSIV_EXAMPLE_DIR "/example/example1.pl0",
      CURSIV_EXAMPLE_DIR "/example/example2.pl0",
      CURSIV_EXAMPLE_DIR "/example/example3.pl0",
      CURSIV_EXAMPLE_DIR "/example/numbers.pl0",
      CURSIV_TEST_DIR "/constructs.pl0",
  };

  for (const char* path : kExamples) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<pl0::ast::Program>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("pl0_grammar_test");
}
