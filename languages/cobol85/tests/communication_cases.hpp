#pragma once

#include <string>
#include <string_view>

#include "cobol85/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"

namespace cobol_communication_cases {

inline void run(const auto& language) {
  namespace ast = cobol85::ast;
  using Kind = ast::CommunicationClauseKind;

  const std::string source = R"COB(IDENTIFICATION DIVISION.
PROGRAM-ID. CDEXAMPLE.
DATA DIVISION.
COMMUNICATION SECTION.
CD IN-CD FOR INITIAL INPUT
 SYMBOLIC QUEUE IS Q-NAME OF PACKET
 SUB-QUEUE-1 S1 SUB-QUEUE-2 S2 SYMBOLIC SUB-QUEUE-3 S3
 MESSAGE DATE DATE-VAR MESSAGE TIME TIME-VAR SOURCE SRC
 TEXT LENGTH LEN-VAR END KEY END-VAR STATUS KEY STAT-VAR COUNT CNT.
01 IN-REC PIC X.
CD OUT-CD FOR OUTPUT DESTINATION COUNT DC TEXT LENGTH LEN-VAR
 STATUS KEY STAT-VAR DESTINATION TABLE OCCURS 3 TIMES INDEXED BY IX-A IX-B
 ERROR KEY ERR-VAR SYMBOLIC DESTINATION DEST-VAR.
01 OUT-REC PIC X.
CD IO-CD INITIAL I-O MESSAGE DATE DATE-VAR MESSAGE TIME TIME-VAR
 SYMBOLIC TERMINAL TERM-VAR TEXT LENGTH LEN-VAR END KEY END-VAR STATUS KEY STAT-VAR.
01 IO-REC PIC X.
CD POS-IN INPUT A1 A2 A3 A4 A5 A6 A7 A8 A9 A10 A11.
01 POS-IN-REC PIC X.
CD POS-IO I-O A1 A2 A3 A4 A5 A6.
01 POS-IO-REC PIC X.
CD BARE-DEST OUTPUT DESTINATION DEST-VAR.
01 BARE-REC PIC X.
PROCEDURE DIVISION.
STOP RUN.
)COB";
  const auto result = cursiv::test::expectCleanParse(*language.parser, source);
  const auto* unit = cursiv::ast_cast<ast::CompilationUnit>(result.value);
  const auto* program =
      unit && unit->programs.size() == 1 ? unit->programs[0] : nullptr;
  const auto* data = program ? program->data : nullptr;

  REQUIRE(data);
  REQUIRE(data->communications.size() == 6);
  CHECK(cursiv::test::validationHelper(language, source).diagnostics.empty());
  for (const auto* entry : data->communications) {
    const auto* record =
        entry->records.size() == 1
            ? cursiv::ast_cast<ast::DataItem>(entry->records[0])
            : nullptr;
    CHECK(entry->parent == data);
    REQUIRE(record);
    CHECK(record->level == "01");
    CHECK(record->parent == entry);
    for (const auto* clause : entry->clauses) {
      CHECK(clause->parent == entry);
      for (const auto* field : clause->fields) CHECK(field->parent == clause);
    }
  }
  const auto* input = data->communications[0];
  const Kind inputKinds[] = {
      Kind::queue,       Kind::subQueue1,   Kind::subQueue2,   Kind::subQueue3,
      Kind::messageDate, Kind::messageTime, Kind::source,      Kind::textLength,
      Kind::endKey,      Kind::statusKey,   Kind::messageCount};
  REQUIRE(input->initial);
  CHECK(input->direction == "INPUT");
  REQUIRE(input->clauses.size() == 11);
  for (unsigned i = 0; i < 11; ++i) {
    CHECK(input->clauses[i]->kind == inputKinds[i]);
    CHECK(input->clauses[i]->fields.size() == 1);
  }
  const auto* queue = input->clauses[0]->fields[0];
  CHECK(queue->name == "Q-NAME");
  REQUIRE(queue->qualifiers.size() == 1);
  CHECK(queue->qualifiers[0] == "PACKET");
  const auto* output = data->communications[1];
  const Kind outputKinds[] = {Kind::destinationCount, Kind::textLength,
                              Kind::statusKey,        Kind::destinationTable,
                              Kind::errorKey,         Kind::destination};
  REQUIRE(!output->initial);
  CHECK(output->direction == "OUTPUT");
  REQUIRE(output->clauses.size() == 6);
  for (unsigned i = 0; i < 6; ++i)
    CHECK(output->clauses[i]->kind == outputKinds[i]);
  const auto* table = output->clauses[3];
  CHECK(table->occurs == "3");
  REQUIRE(table->indexes.size() == 2);
  CHECK(table->indexes[0] == "IX-A");
  CHECK(table->indexes[1] == "IX-B");
  CHECK(table->fields.empty());
  const auto* io = data->communications[2];
  REQUIRE(io->initial);
  CHECK(io->direction == "I-O");
  REQUIRE(io->clauses.size() == 6);
  CHECK(io->clauses[2]->kind == Kind::terminal);
  for (unsigned i = 3; i < 5; ++i) {
    const auto* positional = data->communications[i];
    const unsigned count = i == 3 ? 11 : 6;
    REQUIRE(positional->clauses.size() == 1);
    CHECK(positional->clauses[0]->kind == Kind::unnamed);
    REQUIRE(positional->clauses[0]->fields.size() == count);
    CHECK(positional->clauses[0]->fields[0]->name == "A1");
    CHECK(positional->clauses[0]->fields[count - 1]->name ==
          (i == 3 ? "A11" : "A6"));
  }
  REQUIRE(data->communications[5]->clauses.size() == 1);
  CHECK(data->communications[5]->clauses[0]->kind == Kind::destination);
  const std::string prefix =
      "IDENTIFICATION DIVISION. PROGRAM-ID. C. DATA DIVISION. COMMUNICATION "
      "SECTION. ";
  const std::string suffix = ". 01 REC-A PIC X. PROCEDURE DIVISION. STOP RUN.";
  for (const std::string_view body :
       {"CD X INITIAL OUTPUT", "CD X INPUT DESTINATION COUNT DC",
        "CD X OUTPUT QUEUE Q-NAME", "CD X I-O COUNT CNT",
        "CD X OUTPUT DESTINATION TABLE OCCURS 3 INDEXED BY", "CD X INPUT A1 A2",
        "CD X I-O A1 A2 A3 A4 A5", "CD X INPUT UNKNOWN A1"}) {
    const std::string invalid = prefix + std::string(body) + suffix;
    const auto bad = language.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
  const auto missing = cursiv::test::validationHelper(
      language, prefix + "CD X INPUT. PROCEDURE DIVISION. STOP RUN.");
  bool found = false;
  for (const auto& diagnostic : missing.diagnostics)
    found |=
        diagnostic.code && *diagnostic.code == "cobol85.communication-record";
  CHECK(found);
}

}  // namespace cobol_communication_cases
