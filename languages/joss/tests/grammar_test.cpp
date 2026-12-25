// The smoke test of the language: every document under tests/ and the example
// parse clean, and one is read back for real field values.

#include <iterator>
#include <string>

#include "command_lists.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "joss/CoreServices.hpp"
#include "joss/JossGrammar.hpp"
#include "joss/ast.hpp"
#include "native_followup_cases.hpp"

namespace {

void the_examples_parse() {
  for (const auto text : {"\n__", "\r__", "  \r\n__"})
    CHECK(joss::form_layout(text).value == "__");
  REQUIRE(!joss::form_layout("  "));
  REQUIRE(!joss::form_layout("\r\n"));
  REQUIRE(!joss::unquote(""));
  REQUIRE(!joss::unquote("\"abc'"));
  CHECK(joss::unquote("''").value == "");

  const auto language = cursiv::createLanguage<joss::JossCoreServices,
                                               joss::JossSharedCoreServices,
                                               joss::install_core_module>();

  joss_native_followup::run(language);
  joss_command_lists::run(language);

  const char* const docs[] = {
      CURSIV_TEST_DIR "/statements.joss",   //
      CURSIV_TEST_DIR "/expressions.joss",  //
      CURSIV_TEST_DIR "/readback.joss",     //
      CURSIV_EXAMPLE_DIR "/projectile.joss",
  };

  // The texts must outlive every read of the parsed trees below: every
  // string_view in a CST/AST points into them.
  std::string texts[std::size(docs)];
  for (std::size_t i = 0; i < std::size(docs); ++i)
    texts[i] = cursiv::test::readFile(docs[i]);

  for (std::size_t i = 0; i < std::size(docs); ++i) {
    REQUIRE(!texts[i].empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, texts[i]);

    const auto* const root = result.valueAs<joss::ast::Program>();
    CHECK(root != nullptr);
  }

  // Read real field values back out of readback.joss: a converter that
  // silently yields the wrong value would still pass every structural check
  // above.
  const cursiv::ParseResult result =
      language.language.parser->parse(texts[2], cursiv::kNoCancel);
  const auto& program = *static_cast<const joss::ast::Program*>(result.value);
  REQUIRE(program.statements.size() == 2);

  REQUIRE(program.statements[0]->type ==
          &cursiv::kAstTypeTag<joss::ast::AssignStmt>);
  const auto& first =
      *static_cast<const joss::ast::AssignStmt*>(program.statements[0]);
  REQUIRE(first.assignment != nullptr);
  REQUIRE(first.assignment->target != nullptr);
  CHECK(first.assignment->target->name == "A");
  REQUIRE(first.assignment->value != nullptr);
  REQUIRE(first.assignment->value->type ==
          &cursiv::kAstTypeTag<joss::ast::NumberLit>);
  CHECK(static_cast<const joss::ast::NumberLit*>(first.assignment->value)
            ->value == 3.0);

  REQUIRE(program.statements[1]->type ==
          &cursiv::kAstTypeTag<joss::ast::AssignStmt>);
  const auto& second =
      *static_cast<const joss::ast::AssignStmt*>(program.statements[1]);
  REQUIRE(second.assignment != nullptr);
  REQUIRE(second.assignment->target != nullptr);
  CHECK(second.assignment->target->name == "B");
  REQUIRE(second.assignment->value != nullptr);
  REQUIRE(second.assignment->value->type ==
          &cursiv::kAstTypeTag<joss::ast::BinMath>);
  const auto& sum =
      *static_cast<const joss::ast::BinMath*>(second.assignment->value);
  CHECK(sum.op == joss::ast::MathOp::add);
  REQUIRE(sum.left != nullptr);
  CHECK(sum.left->type == &cursiv::kAstTypeTag<joss::ast::Variable>);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("joss_grammar_test");
}
