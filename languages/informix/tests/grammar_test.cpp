// The smoke test of the language: every corpus document parses clean, and
// one is read back field by field to catch a converter that silently
// mismaps its value.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "informix/CoreServices.hpp"
#include "informix/ast.hpp"
#include "native_followup_cases.hpp"

namespace {

const char* const kExamples[] = {
    "example1.4gl",
    "example2.4gl",
    "example3.4gl",
    "order_entry.4gl",
};

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<informix::InformixCoreServices,
                               informix::InformixSharedCoreServices,
                               informix::install_core_module>();
    cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "MAIN\n DEFINE X INTEGER\n LET X = 1\nEND MAIN\n");
  }

  const auto language =
      cursiv::createLanguage<informix::InformixCoreServices,
                             informix::InformixSharedCoreServices,
                             informix::install_core_module>();
  informix_native_followup::run(language);

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<informix::ast::Program>();
    REQUIRE(root != nullptr);

    const auto& program = *root;
    CHECK(program.main != nullptr);
  }

  // coverage.4gl (not part of the upstream corpus): SQL DDL/DML,
  // cursors, dynamic SQL, transactions, records/arrays/LIKE types,
  // datetime/interval qualifiers, screen and menu statements, a labelled
  // GOTO and a REPORT with FORMAT -- none of which the upstream corpus
  // reaches.
  {
    const std::string text =
        cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/coverage.4gl");
    REQUIRE(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<informix::ast::Program>();
    REQUIRE(root != nullptr);
    const auto& program = *root;
    CHECK(program.definitions.size() == 3);
  }

  // example3.4gl, read back field by field: three DEFINE groups sharing one
  // DEFINE, and the statement sequence a bare juxtaposition
  // ("LET i = f + 1 DISPLAY i") folds into two statements.
  const std::string text =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/example3.4gl");
  const cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  const auto& program =
      *static_cast<const informix::ast::Program*>(result.value);
  const informix::ast::MainBlock& main = *program.main;

  REQUIRE(main.types.size() == 1);
  REQUIRE(main.types[0]->groups.size() == 3);
  const informix::ast::VarGroup& g2 = *main.types[0]->groups[2];
  REQUIRE(g2.names.size() == 1);
  CHECK(g2.names[0] == "c");
  REQUIRE(g2.type->type == &cursiv::kAstTypeTag<informix::ast::ScalarType>);
  const auto& cType = *static_cast<const informix::ast::ScalarType*>(g2.type);
  CHECK(cType.keyword == "CHAR");
  REQUIRE(cType.size1.has_value());
  CHECK(*cType.size1 == 20);

  REQUIRE(main.body.size() == 9);
  REQUIRE(main.body[0]->type == &cursiv::kAstTypeTag<informix::ast::LetStmt>);
  const auto& let0 = *static_cast<const informix::ast::LetStmt*>(main.body[0]);
  REQUIRE(let0.target->type == &cursiv::kAstTypeTag<informix::ast::NameRef>);
  const auto& target0 =
      *static_cast<const informix::ast::NameRef*>(let0.target);
  CHECK(target0.name == "c");
  REQUIRE(let0.values.size() == 1);
  REQUIRE(let0.values[0]->type ==
          &cursiv::kAstTypeTag<informix::ast::StringLit>);
  const auto& lit0 =
      *static_cast<const informix::ast::StringLit*>(let0.values[0]);
  CHECK(lit0.value == "99");

  // BETWEEN/LIKE/IS NULL/comparisons take the full arithmetic/concatenation
  // expression as their operand, not a bare atom: `a + b BETWEEN c AND d`
  // is `(a + b) BETWEEN c AND d`, not `a + (b BETWEEN c AND d)`.
  {
    const std::string precText =
        "MAIN\n"
        "  DEFINE a, b, c, d, x SMALLINT\n"
        "  LET x = a + b BETWEEN c AND d\n"
        "END MAIN\n";
    const cursiv::ParseResult precResult =
        cursiv::test::expectCleanParse(*language.language.parser, precText);

    const auto& precProgram =
        *static_cast<const informix::ast::Program*>(precResult.value);
    REQUIRE(precProgram.main != nullptr);
    REQUIRE(precProgram.main->body.size() == 1);
    REQUIRE(precProgram.main->body[0]->type ==
            &cursiv::kAstTypeTag<informix::ast::LetStmt>);
    const auto& precLet =
        *static_cast<const informix::ast::LetStmt*>(precProgram.main->body[0]);
    REQUIRE(precLet.values.size() == 1);
    REQUIRE(precLet.values[0]->type ==
            &cursiv::kAstTypeTag<informix::ast::BetweenExpr>);
    const auto& precBetween =
        *static_cast<const informix::ast::BetweenExpr*>(precLet.values[0]);
    REQUIRE(precBetween.operand != nullptr);
    CHECK(precBetween.operand->type ==
          &cursiv::kAstTypeTag<informix::ast::BinaryExpr>);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("informix_grammar_test");
}
