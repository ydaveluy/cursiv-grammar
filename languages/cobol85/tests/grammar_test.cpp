#include "audit_regressions.hpp"
#include "communication_cases.hpp"
// The smoke test of the language: every document under example/ parses clean
// (no recovery) and builds a CompilationUnit with at least one program.

#include <filesystem>
#include <string>

#include "cobol85/CoreServices.hpp"
#include "cobol85/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<cobol85::Cobol85CoreServices,
                             cobol85::Cobol85SharedCoreServices,
                             cobol85::install_core_module>();

  cobol_communication_cases::run(language.language);

  int checked = 0;
  // data-division.cbl and procedure-division.cbl live beside this test, not
  // in the corpus: they exercise clauses and statements example1.cbl alone
  // does not reach.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".cbl")
        continue;
      const std::string path = entry.path().string();

      const std::string text = cursiv::test::readFile(path);
      CHECK(!text.empty());

      const cursiv::ParseResult result =
          cursiv::test::expectCleanParse(*language.language.parser, text, path);

      const auto* const root = result.valueAs<cobol85::ast::CompilationUnit>();
      REQUIRE(root != nullptr);
      const auto& unit = *root;
      REQUIRE(!unit.programs.empty());
      ++checked;
    }
  }

  REQUIRE(checked != 0);

  // AND binds tighter than OR in a condition (IBM Enterprise COBOL Language
  // Reference, "Combined Conditions"): `A > B OR A = C AND D > 0` reads
  // `(A > B) OR ((A = C) AND (D > 0))`, not a flat left-to-right chain.
  {
    const std::string text =
        "IDENTIFICATION DIVISION.\n"
        "PROGRAM-ID. Probe.\n"
        "PROCEDURE DIVISION.\n"
        "IF A > B OR A = C AND D > 0\n"
        "    DISPLAY \"one\"\n"
        "END-IF.\n"
        "STOP RUN.\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& unit =
        *static_cast<const cobol85::ast::CompilationUnit*>(result.value);
    const auto& proc = *unit.programs[0]->procedure;
    const auto& ifStmt =
        *static_cast<const cobol85::ast::IfStatement*>(proc.statements[0]);
    const auto& root =
        *static_cast<const cobol85::ast::CondBinary*>(ifStmt.cond);
    CHECK(root.op == "OR");
    const auto& right =
        *static_cast<const cobol85::ast::CondBinary*>(root.right);
    CHECK(right.op == "AND");
  }

  // A name alone after `AND` or `OR` is a condition name, whatever comes next;
  // an operator makes it part of the relation before.
  for (const std::string_view next : {"", "THEN ", "AND D > 0 "})
    for (const std::string_view name : {"C", "NOT C", "C + 1", "> C"}) {
      const std::string text =
          "IDENTIFICATION DIVISION.\nPROGRAM-ID. Probe.\n"
          "PROCEDURE DIVISION.\nIF A > B OR " +
          std::string(name) + " " + std::string(next) +
          "IF X = 1 STOP RUN END-IF END-IF.\n";
      const cursiv::ParseResult result =
          cursiv::test::expectCleanParse(*language.language.parser, text);
      std::size_t names = 0, relations = 0;
      for (const auto* node : result.nodes()) {
        names += cursiv::ast_cast<cobol85::ast::CondNameRef>(node) ? 1 : 0;
        relations += cursiv::ast_cast<cobol85::ast::AbbrevCond>(node) ? 1 : 0;
      }
      CHECK(names == (name.ends_with("C") && !name.starts_with(">") ? 1 : 0));
      CHECK(names + relations == 1);
    }

  // Abbreviated combined relation condition: `A > (B AND C)` is short for
  // `A > B AND A > C` -- the parenthesized list distributes the same left
  // operand and relational operator over each element.
  {
    const std::string text =
        "IDENTIFICATION DIVISION.\n"
        "PROGRAM-ID. Probe.\n"
        "PROCEDURE DIVISION.\n"
        "IF A > (B AND C)\n"
        "    DISPLAY \"one\"\n"
        "END-IF.\n"
        "STOP RUN.\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& unit =
        *static_cast<const cobol85::ast::CompilationUnit*>(result.value);
    const auto& proc = *unit.programs[0]->procedure;
    const auto& ifStmt =
        *static_cast<const cobol85::ast::IfStatement*>(proc.statements[0]);
    const auto& root =
        *static_cast<const cobol85::ast::CondBinary*>(ifStmt.cond);
    CHECK(root.op == "AND");
    const auto& left =
        *static_cast<const cobol85::ast::RelationCond*>(root.left);
    CHECK(left.op == ">");
    const auto& right2 =
        *static_cast<const cobol85::ast::AbbrevCond*>(root.right);
    CHECK(right2.op.empty());
    CHECK(!right2.negated);
  }

  // AND binds tighter than OR inside the parenthesized list too: `A > (B
  // AND C OR D)` reads `((A > B) AND (A > C)) OR (A > D)`, not a flat
  // left-to-right chain (IBM's Enterprise COBOL reference ties an
  // abbreviated combined relation condition to the same element-sequence
  // rule as an ordinary combined condition).
  {
    const std::string text =
        "IDENTIFICATION DIVISION.\n"
        "PROGRAM-ID. Probe.\n"
        "PROCEDURE DIVISION.\n"
        "IF A > (B AND C OR D)\n"
        "    DISPLAY \"one\"\n"
        "END-IF.\n"
        "STOP RUN.\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& unit =
        *static_cast<const cobol85::ast::CompilationUnit*>(result.value);
    const auto& proc = *unit.programs[0]->procedure;
    const auto& ifStmt =
        *static_cast<const cobol85::ast::IfStatement*>(proc.statements[0]);
    const auto& root =
        *static_cast<const cobol85::ast::CondBinary*>(ifStmt.cond);
    CHECK(root.op == "OR");
    const auto& right3 =
        *static_cast<const cobol85::ast::AbbrevCond*>(root.right);
    REQUIRE(right3.value != nullptr);
    const auto& left2 =
        *static_cast<const cobol85::ast::CondBinary*>(root.left);
    CHECK(left2.op == "AND");
    const auto& innerLeft =
        *static_cast<const cobol85::ast::RelationCond*>(left2.left);
    CHECK(innerLeft.op == ">");
  }

  {
    const std::string text =
        "IDENTIFICATION DIVISION.\n"
        "PROGRAM-ID. Probe.\n"
        "DATA DIVISION.\n"
        "WORKING-STORAGE SECTION.\n"
        "01  WS-A PIC 9(4) COMP PIC X(4).\n"
        "PROCEDURE DIVISION.\n"
        "STOP RUN.\n";
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& unit =
        *static_cast<const cobol85::ast::CompilationUnit*>(result.value);
    const auto& item = *static_cast<const cobol85::ast::DataItem*>(
        unit.programs[0]->data->workingStorage[0]);
    REQUIRE(item.pictures.size() == 2);
    CHECK(item.pictures[0] == "9(4)");
    CHECK(item.pictures[1] == "X(4)");
  }

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "IDENTIFICATION DIVISION.\nPROGRAM-ID. Attributes.\n"
        "DATA DIVISION.\nWORKING-STORAGE SECTION.\n"
        "01 ITEM GLOBAL PIC X JUSTIFIED RIGHT BLANK WHEN ZERO.\n"
        "PROCEDURE DIVISION.\nSTOP RUN.\n");
    const cobol85::ast::DataItem* item = nullptr;
    for (const auto* node : parsed.nodes())
      if (const auto* value = cursiv::ast_cast<cobol85::ast::DataItem>(node))
        item = value;
    using Attribute = cobol85::ast::DataAttribute;

    REQUIRE(item);
    REQUIRE(item->attributes.size() == 3);
    CHECK(item->attributes[0] == Attribute::global);
    CHECK(item->attributes[1] == Attribute::justified);
    CHECK(item->attributes[2] == Attribute::blankWhenZero);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("cobol85_grammar_test");
}
