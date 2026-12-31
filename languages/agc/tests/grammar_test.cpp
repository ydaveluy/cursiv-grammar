// AGC end to end: every corpus document under example/ parses clean (no
// repair, no diagnostics), and one of them is read back field by field.

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <variant>

#include "agc/ast.hpp"
#include "agc/generated/Agc/Module.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"

namespace {

namespace ast = agc::ast;
namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      agc::generated::Agc::createParser();
  return *p;
}

// Every document under example/ parses without repair and leaves no
// diagnostic: a converter that quietly refused would still leave the root
// type right, which is why diagnostics are checked here and not only the
// CST. This covers the thirteen corpus documents plus scratch.agc, written
// for the constructs none of them reaches.
void every_example_parses_clean() {
  int seen = 0;
  const fs::path example_dir = fs::path(CURSIV_EXAMPLE_DIR) / "example";
  for (const fs::path& dir : {example_dir, fs::path(CURSIV_TEST_DIR)}) {
    for (const auto& entry : fs::directory_iterator(dir)) {
      if (entry.path().extension() != ".agc") continue;
      ++seen;
      const std::string src = cursiv::test::readFile(entry.path().string());
      CHECK(!src.empty());
      const cursiv::ParseResult r = cursiv::test::expectCleanParse(
          engine(), src, entry.path().filename().string());

      CHECK(r.valueAs<ast::Document>() != nullptr);
    }
  }
  CHECK(seen == 14);  // 13 corpus documents + scratch.agc
}

template <class T, class... Nodes>
const T* line_as(const std::variant<Nodes...>& line) {
  const T* const* p = std::get_if<T*>(&line);
  return p != nullptr ? *p : nullptr;
}

// A handful of real fields read back out of one document, so a converter or
// an `assign<>` that silently landed in the wrong member does not pass.
void field_values_of_one_document() {
  const fs::path path =
      fs::path(CURSIV_EXAMPLE_DIR) / "example" / "DUMMY_501_INITIALIZATION.agc";
  const std::string src = cursiv::test::readFile(path.string());
  CHECK(!src.empty());
  const cursiv::ParseResult r =
      cursiv::test::expectCleanParse(engine(), src, path.filename().string());

  const ast::Document* const doc = r.valueAs<ast::Document>();
  REQUIRE(doc != nullptr);

  // A known opcode starts an instruction on its own physical line.
  // Operand-only continuation rows remain attached to their instruction.
  int comments = 0;
  int blanks = 0;
  const ast::InstructionLine* bank = nullptr;
  const ast::InstructionLine* beginner = nullptr;
  const ast::InstructionLine* exitloc2 = nullptr;

  for (const auto& line : doc->lines) {
    if (const ast::CommentLine* c = line_as<ast::CommentLine>(line);
        c != nullptr) {
      ++comments;
    } else if (line_as<ast::BlankLine>(line) != nullptr) {
      ++blanks;
    } else if (const ast::InstructionLine* ins =
                   line_as<ast::InstructionLine>(line);
               ins != nullptr) {
      if (ins->label.empty() && ins->opcode == "BANK") bank = ins;
      if (ins->label == "BEGINNER") beginner = ins;
      if (ins->label == "EXITLOC2") exitloc2 = ins;
    }
  }

  CHECK(comments >= 10);  // the header's `# Copyright:` block and others
  (void)blanks;  // `EOL` is a run of `\r\n` bytes: a blank line between two
                 // others is absorbed into the trailing EOL of the one
                 // before it, so a document can legitimately hold none.

  CHECK(bank != nullptr);
  if (bank != nullptr) {
    CHECK(bank->label.empty());
    CHECK(bank->arguments.size() == 1);
    if (bank->arguments.size() == 1) {
      CHECK(bank->arguments[0]->expressions.size() == 1);
      if (bank->arguments[0]->expressions.size() == 1) {
        const ast::Expression* e = bank->arguments[0]->expressions[0];
        CHECK(e->terms.size() == 1);
        if (e->terms.size() == 1) {
          const ast::MulExpr* m = e->terms[0]->operand;
          CHECK(m != nullptr && m->terms.size() == 1);
          if (m != nullptr && m->terms.size() == 1) {
            const ast::VariableRef* operand = m->terms[0]->operand;
            CHECK(operand != nullptr && operand->name == "33");
          }
        }
      }
    }
  }

  CHECK(beginner != nullptr);
  if (beginner != nullptr) {
    CHECK(beginner->label == "BEGINNER");
    CHECK(beginner->opcode == "TC");
    CHECK(beginner->opcode2.empty());
    CHECK(beginner->arguments.size() == 1);
    if (beginner->arguments.size() == 1)
      CHECK(beginner->arguments[0]->expressions.size() == 1);
  }

  // EXITLOC2 opens on its own operand row ("OCT 00105 # ...").
  CHECK(exitloc2 != nullptr);
  if (exitloc2 != nullptr) {
    CHECK(exitloc2->opcode == "OCT");
    CHECK(!exitloc2->arguments.empty());
    if (!exitloc2->arguments.empty())
      CHECK(exitloc2->arguments[0]->comment ==
            "# 5.1 MODE GOES WITH READACCS.");
  }
}

// A row of blanks between two instructions is a BlankLine: it does not
// continue the instruction before it.
void blank_row_ends_the_instruction() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(), "L1\tTC\tFOO\n\tCAF\tZERO\n\t\nL2\tTC\tBAR\n");

  const ast::Document* const doc = r.valueAs<ast::Document>();
  REQUIRE(doc != nullptr);
  REQUIRE(doc->lines.size() == 4);
  const ast::InstructionLine* const first =
      line_as<ast::InstructionLine>(doc->lines[0]);
  CHECK(first != nullptr && first->label == "L1" &&
        first->arguments.size() == 1);
  const auto* second = line_as<ast::InstructionLine>(doc->lines[1]);
  CHECK(second != nullptr && second->opcode == "CAF");
  CHECK(line_as<ast::BlankLine>(doc->lines[2]) != nullptr);
  const ast::InstructionLine* const last =
      line_as<ast::InstructionLine>(doc->lines[3]);
  CHECK(last != nullptr && last->label == "L2");
}

// The rows after an instruction: operands and comments continue it, an opcode
// or `ERASE` opens the next line.
void continuation_rows() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(),
      "\tTC\tFOO\n\tBAR # b\n\t# c\n \tTCF +2\n\tCAF\tZERO\n"
      "\tERASE\n\tDXCH\n\tERASED\n");

  const auto* const doc = r.valueAs<ast::Document>();
  REQUIRE(doc != nullptr && doc->lines.size() == 5);
  const auto* const first = line_as<ast::InstructionLine>(doc->lines[0]);
  REQUIRE(first != nullptr && first->arguments.size() == 3);
  CHECK(first->arguments[1]->expressions.size() == 1);
  CHECK(first->arguments[1]->comment == "# b");
  CHECK(first->arguments[2]->expressions.empty());
  CHECK(first->arguments[2]->comment == "# c");
  const auto* const second = line_as<ast::InstructionLine>(doc->lines[1]);
  CHECK(second && second->opcode == "TCF" && second->arguments.size() == 1);
  const auto* const third = line_as<ast::InstructionLine>(doc->lines[2]);
  CHECK(third && third->opcode == "CAF" && third->arguments.size() == 1);
  CHECK(line_as<ast::EraseLine>(doc->lines[3]) != nullptr);
  const auto* const last = line_as<ast::InstructionLine>(doc->lines[4]);
  REQUIRE(last != nullptr && last->arguments.size() == 2);
  CHECK(last->arguments[1]->expressions.size() == 1);
  CHECK(!engine()
             .parse("\tTC\tFOO\n\tERASE\n\tBAR\n", cursiv::kNoCancel)
             .diagnostics.empty());
}

void native_source_lines() {
  const auto result =
      cursiv::test::expectCleanParse(engine(),
                                     "$CONSTANTS.agc\n\tECADR\tFOO#comment\n"
                                     "\t2CADR\tBAR\n\tTC\tFOO");

  const auto* doc = result.valueAs<ast::Document>();
  REQUIRE(doc != nullptr && doc->lines.size() == 4);
  const auto* include = line_as<ast::SourceInclude>(doc->lines[0]);
  CHECK(include && include->path == "CONSTANTS.agc");
  const auto* first = line_as<ast::InstructionLine>(doc->lines[1]);
  CHECK(first && first->opcode == "ECADR" && first->arguments.size() == 1);
  if (first && first->arguments.size() == 1)
    CHECK(first->arguments[0]->comment == "#comment");
  const auto* second = line_as<ast::InstructionLine>(doc->lines[2]);
  CHECK(second && second->opcode == "2CADR");
  const auto* last = line_as<ast::InstructionLine>(doc->lines[3]);
  CHECK(last && last->opcode == "TC");
  cursiv::test::expectCleanParse(engine(), "");
}

void mnemonic_labels() {
  const auto parsed = cursiv::test::expectCleanParse(
      engine(), "TC\tAXT,1\tCAF\nCAF\tAXT,2\tFOO\n");
  const auto* doc = parsed.valueAs<ast::Document>();
  REQUIRE(doc && doc->lines.size() == 2);
  const auto* first = line_as<ast::InstructionLine>(doc->lines[0]);
  const auto* second = line_as<ast::InstructionLine>(doc->lines[1]);
  CHECK(first && first->label == "TC" && first->opcode == "AXT,1" &&
        first->opcode2 == "CAF");
  CHECK(second && second->label == "CAF" && second->opcode == "AXT,2");
  const auto invalid = engine().parse("AXT,1\tTC\tFOO\n", cursiv::kNoCancel);
  CHECK(!invalid.accepted || invalid.cst().recovered() ||
        !invalid.diagnostics.empty());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  every_example_parses_clean();
  field_values_of_one_document();
  blank_row_ends_the_instruction();
  continuation_rows();
  native_source_lines();
  mnemonic_labels();
  return cursiv::test::report("agc_grammar_test");
}
