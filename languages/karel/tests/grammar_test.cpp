// The smoke test of the language: build the container the way a workspace
// does, parse every file under example/, and check the tree.

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "karel/CoreServices.hpp"
#include "karel/ast.hpp"

namespace {

int fail(const char* what) {
  std::fprintf(stderr, "karel: %s\n", what);
  return 1;
}

std::string read_file(const char* path) {
  std::ifstream file(path);
  return {std::istreambuf_iterator<char>(file),
          std::istreambuf_iterator<char>()};
}

}  // namespace

int main() {
  const auto language = cursiv::createLanguage<karel::KarelCoreServices,
                                               karel::KarelSharedCoreServices,
                                               karel::install_core_module>();

  // example1.karel: one subroutine, two top-level statements (an ITERATE and
  // a call that nothing requires to resolve).
  {
    const std::string text = read_file(CURSIV_EXAMPLE1);
    if (text.empty()) return fail("example1.karel is not readable");

    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered())
      return fail("example1.karel does not parse clean");

    const cursiv::AstNode* const root = result.value;
    if (root == nullptr ||
        root->type != &cursiv::kAstTypeTag<karel::ast::Program>)
      return fail("example1.karel built no Program");

    const auto& program = *static_cast<const karel::ast::Program*>(root);
    if (program.definitions.size() != 1)
      return fail("example1.karel: wrong definition count");
    if (program.definitions[0]->name != "turnright")
      return fail("example1.karel: wrong definition name");
    if (program.statements.size() != 2)
      return fail("example1.karel: wrong statement count");
  }

  // patrol.karel: every instruction, every condition, WHILE, ITERATE, a
  // nested block and a dangling ELSE, two subroutines, one calling the other.
  {
    const std::string text = read_file(CURSIV_PATROL);
    if (text.empty()) return fail("patrol.karel is not readable");

    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered())
      return fail("patrol.karel does not parse clean");

    const cursiv::AstNode* const root = result.value;
    if (root == nullptr ||
        root->type != &cursiv::kAstTypeTag<karel::ast::Program>)
      return fail("patrol.karel built no Program");

    const auto& program = *static_cast<const karel::ast::Program*>(root);
    if (program.definitions.size() != 2)
      return fail("patrol.karel: wrong definition count");
    if (program.statements.empty()) return fail("patrol.karel: no statements");

    // The dangling ELSE binds to the nearer IF (LEFT-IS-CLEAR), not the
    // outer one (FRONT-IS-CLEAR): the nested BEGIN block holds one
    // statement, a Conditional carrying its own else branch.
    const auto* const block =
        std::get<karel::ast::Block*>(program.statements[3]);
    if (block == nullptr || block->statements.size() != 1)
      return fail("patrol.karel: unexpected nested block shape");
    const auto* const outer =
        std::get<karel::ast::Conditional*>(block->statements[0]);
    if (outer == nullptr || outer->elseBranch.has_value())
      return fail("patrol.karel: outer IF should carry no ELSE of its own");
    const auto* const inner =
        std::get<karel::ast::Conditional*>(outer->thenBranch);
    if (inner == nullptr || !inner->elseBranch.has_value())
      return fail("patrol.karel: dangling ELSE did not bind to the inner IF");
  }

  {
    const auto result = language.language.parser->parse(
        "BEGINNING-OF-PROGRAM DEFINE MOVE-CUSTOM AS MOVE "
        "BEGINNING-OF-EXECUTION ITERATE 000123456789012345678901234567890 "
        "TIMES "
        "MOVE-CUSTOM END-OF-EXECUTION END-OF-PROGRAM",
        cursiv::kNoCancel);
    const auto* program = result.valueAs<karel::ast::Program>();
    const auto* iteration =
        program && program->statements.size() == 1
            ? std::get_if<karel::ast::Iteration*>(&program->statements[0])
            : nullptr;
    if (!result.accepted || result.cst().recovered() ||
        !result.diagnostics.empty() || !program ||
        program->definitions.size() != 1 ||
        program->definitions[0]->name != "MOVE-CUSTOM" || !iteration ||
        !*iteration ||
        (*iteration)->count != "000123456789012345678901234567890")
      return fail(
          "native identifier or arbitrary decimal iteration count lost");
  }
  {
    const auto result = language.language.parser->parse(
        "BEGINNING-OF-PROGRAM BEGINNING-OF-EXECUTION ITERATE 1 2 TIMES MOVE "
        "END-OF-EXECUTION END-OF-PROGRAM",
        cursiv::kNoCancel);
    const auto* program = result.valueAs<karel::ast::Program>();
    const auto* iteration =
        program && program->statements.size() == 1
            ? std::get_if<karel::ast::Iteration*>(&program->statements[0])
            : nullptr;
    if (!result.accepted || result.cst().recovered() ||
        !result.diagnostics.empty() || !iteration || !*iteration ||
        (*iteration)->count != "12")
      return fail(
          "native digit rule joins an iteration count across whitespace");
  }
  for (const char* reserved :
       {"MOVE", "BEGIN", "FRONT-IS-CLEAR", "END-OF-PROGRAM"}) {
    const auto source = std::string("BEGINNING-OF-PROGRAM DEFINE ") + reserved +
                        " AS MOVE BEGINNING-OF-EXECUTION TURNOFF "
                        "END-OF-EXECUTION END-OF-PROGRAM";
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    if (result.accepted && !result.cst().recovered() &&
        result.diagnostics.empty())
      return fail("reserved keyword accepted as a definition name");
  }

  std::puts("karel: the examples parse");
  return 0;
}
