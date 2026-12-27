#pragma once
#include <string>
#include <vector>

#include "cobol85/CoreServices.hpp"
#include "cobol85/ast.hpp"
#include "cobol85/generated/Cobol85/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/workspace/Document.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = cobol85::generated::Cobol85::createParser();

  namespace ast = cobol85::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "       IDENTIFICATION DIVISION.\n       PROGRAM-ID. A.\n       "
      "PROCEDURE DIVISION.\n           CALL \"P\" USING BY VALUE X Y OMITTED "
      "BY CONTENT "
      "LENGTH OF Y BY REFERENCE Z END-CALL\n           INSPECT X REPLACING ALL "
      "\"A\" BY \"B\" BEFORE INITIAL \"C\"\n           STOP RUN.\n       END "
      "PROGRAM B.\n");

  auto* d = as<ast::CompilationUnit>(r.value);
  auto* p = d && !d->programs.empty() ? d->programs[0] : nullptr;
  auto* proc = p ? p->procedure : nullptr;
  auto* call = proc && proc->statements.size() > 1
                   ? as<ast::CallStatement>(proc->statements[0])
                   : nullptr;
  auto* inspect = proc && proc->statements.size() > 1
                      ? as<ast::InspectStatement>(proc->statements[1])
                      : nullptr;
  CHECK(call && call->using_.size() == 5 &&
        call->using_[0]->mode == ast::CallMode::value &&
        call->using_[1]->mode == ast::CallMode::value &&
        call->using_[2]->mode == ast::CallMode::value &&
        call->using_[2]->omitted &&
        call->using_[3]->mode == ast::CallMode::content &&
        call->using_[3]->modifier.find("LENGTH") != std::string_view::npos &&
        call->using_[4]->mode == ast::CallMode::reference);
  CHECK(inspect && inspect->replacements.size() == 1 &&
        inspect->replacements[0]->patterns.size() == 1 &&
        inspect->replacements[0]->patterns[0]->from &&
        inspect->replacements[0]->patterns[0]->to &&
        inspect->replacements[0]->patterns[0]->boundaries.size() == 1);
  CHECK(p && p->hasEndProgram && p->name == "A" && p->endName == "B");
  {
    const std::string source =
        "       IDENTIFICATION DIVISION.\n       PROGRAM-ID. A.\n       "
        "PROCEDURE DIVISION.\n           INSPECT X CONVERTING \"ab\" TO "
        "\"AB\" AFTER INITIAL \"c\"\n           STOP RUN.\n";
    auto converted = cursiv::test::expectCleanParse(*parser, source);

    auto* unit = as<ast::CompilationUnit>(converted.value);
    auto* program =
        unit && !unit->programs.empty() ? unit->programs[0] : nullptr;
    auto* body = program ? program->procedure : nullptr;
    auto* statement = body && !body->statements.empty()
                          ? as<ast::InspectStatement>(body->statements[0])
                          : nullptr;
    CHECK(statement && statement->converting && !statement->tallying &&
          !statement->replacing && statement->conversion &&
          statement->conversion->from && statement->conversion->to &&
          statement->conversion->boundaries.size() == 1);
    CHECK(statement && statement->conversion &&
          converted.cst().text(statement->conversion->cstNodeId) ==
              "CONVERTING \"ab\" TO \"AB\" AFTER INITIAL \"c\"");
  }
  {
    auto language = cursiv::createLanguage<cobol85::Cobol85CoreServices,
                                           cobol85::Cobol85SharedCoreServices,
                                           cobol85::install_core_module>();
    const std::string input =
        "       IDENTIFICATION DIVISION.\n       PROGRAM-ID. A.\n       "
        "PROCEDURE DIVISION.\n           STOP RUN.\n       END PROGRAM B.\n";
    cursiv::Document doc(
        cursiv::TextDocument::create("memory:test", "cobol85", 0, input));
    doc.parseResult = cursiv::test::expectCleanParse(*parser, input);
    int errors = 0;
    auto sink = [&](cursiv::Diagnostic&&) { ++errors; };
    cursiv::ValidationAcceptor accept(sink, doc, input);
    auto* unit = as<ast::CompilationUnit>(doc.parseResult.value);
    if (unit && !unit->programs.empty())
      language.language.validator->checkEndName(*unit->programs[0], accept);
    else
      CHECK(!"runtime validation receives a compilation unit");
    CHECK(errors == 1);
  }

  {
    const std::string source =
        "IDENTIFICATION DIVISION.\nPROGRAM-ID. NativeProbe.\n"
        "ENVIRONMENT DIVISION.\nINPUT-OUTPUT SECTION.\nFILE-CONTROL.\n"
        "SELECT OPTIONAL INPUT-FILE ASSIGN TO \"file.dat\".\n"
        "DATA DIVISION.\nWORKING-STORAGE SECTION.\n"
        "01 WS-A PIC 9.\n88 SMALL-SET VALUE 1 THRU 9.\n"
        "01 WS-B PIC 9.\n01 WS-TEXT PIC X(3).\n"
        "88 LETTERS VALUE \"A\" THROUGH \"Z\".\n"
        "01 FILL-CHARS PIC X(3) VALUE ALL \"A\".\n"
        "PROCEDURE DIVISION.\n"
        "EVALUATE TRUE\n"
        " WHEN WS-A > 0 AND WS-A < 10 CONTINUE\n"
        " WHEN OTHER CONTINUE\nEND-EVALUATE\n"
        "EVALUATE WS-A > WS-B WHEN FALSE CONTINUE END-EVALUATE\n"
        "IF WS-TEXT = ALL \"A\" CONTINUE END-IF\nSTOP RUN.\n";
    const auto native = cursiv::test::expectCleanParse(*parser, source);

    const auto* unit = native.valueAs<ast::CompilationUnit>();
    const auto* program =
        unit && unit->programs.size() == 1 ? unit->programs[0] : nullptr;
    const auto* proc = program ? program->procedure : nullptr;
    const auto* first =
        proc && proc->statements.size() == 4
            ? cursiv::ast_cast<ast::EvaluateStatement>(proc->statements[0])
            : nullptr;
    const auto* second =
        proc && proc->statements.size() == 4
            ? cursiv::ast_cast<ast::EvaluateStatement>(proc->statements[1])
            : nullptr;
    CHECK(first && first->whenPhrases.size() == 1 &&
          first->whenPhrases[0]->whens.size() == 1 &&
          first->whenPhrases[0]->whens[0]->values.size() == 1 &&
          first->whenPhrases[0]->whens[0]->values[0]->cond &&
          first->hasWhenOther && first->whenOther.size() == 1);
    CHECK(second && second->subjects.size() == 1 && second->subjects[0]->cond &&
          second->whenPhrases.size() == 1 &&
          second->whenPhrases[0]->whens[0]->values[0]->boolLiteral == "FALSE");
    CHECK(program && program->environment &&
          program->environment->files.size() == 1 &&
          program->environment->files[0]->optional_);
    bool range = false, all = false, quotedRange = false, repeatedValue = false;
    for (const auto* node : native.nodes()) {
      if (const auto* item = cursiv::ast_cast<ast::DataItem>(node)) {
        range |= item->level == "88" && item->values.size() == 1 &&
                 item->values[0] == "1 THRU 9";
        quotedRange |= item->name == "LETTERS" && item->values.size() == 1 &&
                       item->values[0] == "\"A\" THROUGH \"Z\"";
        repeatedValue |= item->name == "FILL-CHARS" &&
                         item->values.size() == 1 &&
                         item->values[0] == "ALL \"A\"";
      }
      if (const auto* literal = cursiv::ast_cast<ast::Literal>(node))
        all |= literal->all && literal->text == "A";
    }
    CHECK(range);
    CHECK(quotedRange && repeatedValue);
    CHECK(all);
  }
  {
    // Separator commas and semicolons, and an abbreviated relation with IS.
    const std::string source =
        "       IDENTIFICATION DIVISION.\n       PROGRAM-ID. A.\n"
        "       DATA DIVISION.\n       WORKING-STORAGE SECTION.\n"
        "       77 F, PICTURE 9,999, VALUE 0, COMPUTATIONAL.\n"
        "          88 F1 VALUES 1, 2 3; 4 THRU 5, .\n"
        "       PROCEDURE DIVISION.\n           CALL \"B\" USING X, Y; Z\n"
        "           IF A IS EQUAL TO B AND IS NOT GREATER THAN 1\n"
        "              MOVE T(1, 2) TO X, Y\n           END-IF\n"
        "           IF A = 1 OR IS = 3 AND IS ZERO STOP RUN.\n";
    const auto parsed = cursiv::test::expectCleanParse(*parser, source, source);
    auto* unit = as<ast::CompilationUnit>(parsed.value);
    auto* body = unit && !unit->programs.empty() ? unit->programs[0]->procedure
                                                 : nullptr;
    REQUIRE(body && body->statements.size() == 3);
    auto* call = as<ast::CallStatement>(body->statements[0]);
    CHECK(call && call->using_.size() == 3);
    auto* branch = as<ast::IfStatement>(body->statements[1]);
    auto* both = branch ? as<ast::CondBinary>(branch->cond) : nullptr;
    auto* abbreviated = both ? as<ast::AbbrevCond>(both->right) : nullptr;
    CHECK(abbreviated && abbreviated->negated &&
          abbreviated->op.starts_with("GREATER"));
    branch = as<ast::IfStatement>(body->statements[2]);
    both = branch ? as<ast::CondBinary>(branch->cond) : nullptr;
    both = both ? as<ast::CondBinary>(both->right) : nullptr;
    abbreviated = both ? as<ast::AbbrevCond>(both->right) : nullptr;
    CHECK(both && both->op == "AND" && abbreviated && abbreviated->value &&
          abbreviated->op.empty());
    std::vector<const ast::DataItem*> items;
    for (const auto* node : parsed.nodes())
      if (const auto* item = cursiv::ast_cast<ast::DataItem>(node))
        items.push_back(item);
    REQUIRE(items.size() == 2);
    CHECK(items[0]->pictures[0] == "9,999" && items[0]->values.size() == 1 &&
          items[0]->usages.size() == 1);
    CHECK(items[1]->values.size() == 4);
  }
  // A name alone is a condition, unless an operator makes it an operand.
  struct Condition {
    const char* statement;
    std::size_t names, relations, abbreviated;
  };
  for (const auto& [statement, names, relations, abbreviated] :
       {Condition{"IF C(1) - E = 2 CONTINUE", 0, 1, 0},
        Condition{"IF C(1)*2 = 4 CONTINUE", 0, 1, 0},
        Condition{"IF C -D = 1 CONTINUE", 0, 1, 0},
        Condition{"IF C ** 2 = 4 CONTINUE", 0, 1, 0},
        Condition{"IF A = 1 OR NULL CONTINUE", 0, 1, 1},
        Condition{"IF A = 1 OR C(1) CONTINUE", 1, 1, 0},
        Condition{"IF A = 1 OR C(1) - E CONTINUE", 0, 1, 1},
        Condition{"IF C OR D CONTINUE", 2, 0, 0},
        Condition{"EVALUATE TRUE WHEN C OR D CONTINUE END-EVALUATE", 2, 0, 0},
        Condition{"EVALUATE C WHEN D CONTINUE END-EVALUATE", 0, 0, 0},
        Condition{"EVALUATE TRUE WHEN C - D > 1 CONTINUE END-EVALUATE", 0, 1,
                  0}}) {
    const std::string source =
        std::string(
            "       IDENTIFICATION DIVISION.\n       PROGRAM-ID. A.\n"
            "       PROCEDURE DIVISION.\n           ") +
        statement + ".\n";
    const auto parsed =
        cursiv::test::expectCleanParse(*parser, source, statement);
    std::size_t found[3] = {};
    for (const auto* node : parsed.nodes()) {
      found[0] += cursiv::ast_cast<ast::CondNameRef>(node) != nullptr;
      found[1] += cursiv::ast_cast<ast::RelationCond>(node) != nullptr;
      found[2] += cursiv::ast_cast<ast::AbbrevCond>(node) != nullptr;
    }
    CHECK(found[0] == names && found[1] == relations &&
          found[2] == abbreviated);
  }
  // A subject is a value, or a condition where `NOT` stands before a name.
  for (const auto& [subjects, conditions] :
       {std::pair{"C", 0u}, std::pair{"NOT C", 1u},
        std::pair{"NOT C ALSO D", 1u}, std::pair{"TRUE ALSO NOT C", 1u},
        std::pair{"NOT CT(1)", 1u}, std::pair{"NOT C OF R", 1u}}) {
    const std::string source =
        std::string(
            "       IDENTIFICATION DIVISION.\n       PROGRAM-ID. A.\n"
            "       PROCEDURE DIVISION.\n           EVALUATE ") +
        subjects + " WHEN TRUE CONTINUE END-EVALUATE.\n";
    const auto parsed =
        cursiv::test::expectCleanParse(*parser, source, subjects);
    std::size_t found = 0;
    for (const auto* node : parsed.nodes())
      if (const auto* subject = cursiv::ast_cast<ast::EvaluateSubject>(node))
        found += subject->cond != nullptr;
    CHECK(found == conditions);
  }
  for (const char* statement :
       {"COMPUTE X = FUNCTION MAX(1, , 2)", "MOVE U(1, , 2) TO X",
        "MOVE U(, 1) TO X", "IF X = Y AND ARE EQUAL TO 2 STOP RUN",
        "IF X = Y AND IS 2 STOP RUN"}) {
    const std::string source =
        std::string(
            "       IDENTIFICATION DIVISION.\n       PROGRAM-ID. A.\n"
            "       PROCEDURE DIVISION.\n           ") +
        statement + ".\n";
    CHECK(!parser->parse(source, cursiv::kNoCancel).diagnostics.empty());
  }
}
}  // namespace audit_regressions
