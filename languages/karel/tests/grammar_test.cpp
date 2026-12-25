// The smoke test of the language: build the container the way a workspace
// does, parse every file under example/, and check the tree.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "karel/CoreServices.hpp"
#include "karel/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<karel::KarelCoreServices,
                                               karel::KarelSharedCoreServices,
                                               karel::install_core_module>();

  // example1.karel: one subroutine, two top-level statements (an ITERATE and
  // a call that nothing requires to resolve).
  {
    const std::string text = cursiv::test::readFile(CURSIV_EXAMPLE1);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<karel::ast::Program>();
    REQUIRE(root != nullptr);

    const auto& program = *root;
    REQUIRE(program.definitions.size() == 1);
    CHECK(program.definitions[0]->name == "turnright");
    CHECK(program.statements.size() == 2);
  }

  {
    const char* const path = CURSIV_EXAMPLE_DIR "/harvester.karel";
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(*language.language.parser, text, path);
  }

  // patrol.karel: every instruction, every condition, WHILE, ITERATE, a
  // nested block and a dangling ELSE, two subroutines, one calling the other.
  {
    const std::string text = cursiv::test::readFile(CURSIV_PATROL);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<karel::ast::Program>();
    REQUIRE(root != nullptr);

    const auto& program = *root;
    REQUIRE(program.definitions.size() == 2);
    REQUIRE(!program.statements.empty());

    // The dangling ELSE binds to the nearer IF (LEFT-IS-CLEAR), not the
    // outer one (FRONT-IS-CLEAR): the nested BEGIN block holds one
    // statement, a Conditional carrying its own else branch.
    const auto* const block =
        std::get<karel::ast::Block*>(program.statements[3]);
    REQUIRE(block != nullptr);
    REQUIRE(block->statements.size() == 1);
    const auto* const outer =
        std::get<karel::ast::Conditional*>(block->statements[0]);
    REQUIRE(outer != nullptr);
    REQUIRE(!outer->elseBranch.has_value());
    const auto* const inner =
        std::get<karel::ast::Conditional*>(outer->thenBranch);
    REQUIRE(inner != nullptr);
    CHECK(inner->elseBranch.has_value());
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "BEGINNING-OF-PROGRAM DEFINE MOVE-CUSTOM AS MOVE "
        "BEGINNING-OF-EXECUTION ITERATE 000123456789012345678901234567890 "
        "TIMES "
        "MOVE-CUSTOM END-OF-EXECUTION END-OF-PROGRAM");
    const auto* program = result.valueAs<karel::ast::Program>();
    const auto* iteration =
        program && program->statements.size() == 1
            ? std::get_if<karel::ast::Iteration*>(&program->statements[0])
            : nullptr;

    REQUIRE(program);
    REQUIRE(program->definitions.size() == 1);
    CHECK(program->definitions[0]->name == "MOVE-CUSTOM");
    REQUIRE(iteration);
    REQUIRE(*iteration);
    CHECK((*iteration)->count == "000123456789012345678901234567890");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "BEGINNING-OF-PROGRAM BEGINNING-OF-EXECUTION ITERATE 1 2 TIMES MOVE "
        "END-OF-EXECUTION END-OF-PROGRAM");
    const auto* program = result.valueAs<karel::ast::Program>();
    const auto* iteration =
        program && program->statements.size() == 1
            ? std::get_if<karel::ast::Iteration*>(&program->statements[0])
            : nullptr;

    REQUIRE(iteration);
    REQUIRE(*iteration);
    CHECK((*iteration)->count == "12");
  }
  for (const char* reserved :
       {"MOVE", "BEGIN", "FRONT-IS-CLEAR", "END-OF-PROGRAM"}) {
    const auto source = std::string("BEGINNING-OF-PROGRAM DEFINE ") + reserved +
                        " AS MOVE BEGINNING-OF-EXECUTION TURNOFF "
                        "END-OF-EXECUTION END-OF-PROGRAM";
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("karel_grammar_test");
}
