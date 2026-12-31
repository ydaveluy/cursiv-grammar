#include "audit_regressions.hpp"
// The smoke test of the language: every document under example/ parses
// clean into a Program, and a couple of them are read back field by field
// so a converter that silently yields the wrong value would show here.

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "snobol/CoreServices.hpp"
#include "snobol/ast.hpp"

namespace {

template <class T>
T* as(cursiv::AstNode* node) {
  return (node != nullptr && node->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<T*>(node)
             : nullptr;
}

template <class Language>
void every_example_parses_clean(const Language& language) {
  std::vector<std::filesystem::path> examples;
  // `features.sno` lives beside this test, not in the corpus: it is written
  // here for the constructs the three upstream documents never reach.
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".sno")
        examples.push_back(entry.path());
  std::ranges::sort(examples);
  REQUIRE(!examples.empty());

  for (const std::filesystem::path& example : examples) {
    const std::string path = example.string();
    const std::string text = cursiv::test::readFile(example.string());
    REQUIRE(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, example.filename().string());

    CHECK(as<snobol::ast::Program>(result.value) != nullptr);
  }
}

// `OUTPUT = "Hello World!"` then `END`: a plain assignment and the
// terminator, read back field by field.
template <class Language>
void hello_reads_back(const Language& language) {
  const std::string text = cursiv::test::readFile(
      (std::filesystem::path(CURSIV_EXAMPLE_DIR) / "hello.sno").string());
  cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  snobol::ast::Program* program = as<snobol::ast::Program>(result.value);
  REQUIRE(program != nullptr);
  REQUIRE(program->lines.size() == 2);

  snobol::ast::Statement* assign =
      as<snobol::ast::Statement>(program->lines[0]);
  REQUIRE(assign != nullptr);
  REQUIRE(assign->subject != nullptr);
  CHECK(assign->subject->name == "OUTPUT");
  REQUIRE(assign->replacement.size() == 1);
  snobol::ast::StringLiteral* value =
      as<snobol::ast::StringLiteral>(assign->replacement[0]);
  CHECK(value != nullptr && value->value == "Hello World!");

  CHECK(as<snobol::ast::EndLine>(program->lines[1]) != nullptr);
}

// example2.sno: a pattern match, a transfer to a label, and a transfer to
// END, each read back.
template <class Language>
void example2_reads_back(const Language& language) {
  const std::string text = cursiv::test::readFile(
      (std::filesystem::path(CURSIV_EXAMPLE_DIR) / "example2.sno").string());
  cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  snobol::ast::Program* program = as<snobol::ast::Program>(result.value);
  REQUIRE(program != nullptr);

  snobol::ast::Statement* love = nullptr;
  for (snobol::ast::Line* line : program->lines) {
    snobol::ast::Statement* stmt = as<snobol::ast::Statement>(line);
    if (stmt != nullptr && stmt->subject != nullptr &&
        stmt->subject->name == "Username" && stmt->pattern != nullptr) {
      love = stmt;
      break;
    }
  }
  REQUIRE(love != nullptr);
  REQUIRE(love->transfer != nullptr);
  snobol::ast::StringLiteral* pattern =
      as<snobol::ast::StringLiteral>(love->pattern);
  CHECK(pattern != nullptr && pattern->value == "J");
  CHECK(love->transfer->mode == "S" && love->transfer->label.refText == "LOVE");

  bool sawToEnd = false;
  for (snobol::ast::Line* line : program->lines) {
    snobol::ast::Statement* stmt = as<snobol::ast::Statement>(line);
    if (stmt != nullptr && stmt->transfer != nullptr && stmt->transfer->toEnd) {
      sawToEnd = true;
    }
  }
  CHECK(sawToEnd);
}

// features.sno: `P = N ^ M + 1` -- `^` is tightest and right-associative
// (SNOBOL4's own precedence, highest of the arithmetic operators), so this
// reads as `(N ^ M) + 1`, not `N ^ (M + 1)`.
template <class Language>
void pow_binds_tighter_than_plus(const Language& language) {
  const std::string text = cursiv::test::readFile(
      (std::filesystem::path(CURSIV_TEST_DIR) / "features.sno").string());
  cursiv::ParseResult result =
      language.language.parser->parse(text, cursiv::kNoCancel);
  snobol::ast::Program* program = as<snobol::ast::Program>(result.value);
  REQUIRE(program != nullptr);

  snobol::ast::Statement* p = nullptr;
  for (snobol::ast::Line* line : program->lines) {
    snobol::ast::Statement* stmt = as<snobol::ast::Statement>(line);
    if (stmt != nullptr && stmt->subject != nullptr &&
        stmt->subject->name == "P") {
      p = stmt;
      break;
    }
  }
  REQUIRE(p != nullptr);
  REQUIRE(p->replacement.size() == 1);
  snobol::ast::BinaryExpr* plus =
      as<snobol::ast::BinaryExpr>(p->replacement[0]);
  snobol::ast::BinaryExpr* pow =
      plus != nullptr ? as<snobol::ast::BinaryExpr>(plus->left) : nullptr;
  CHECK(plus != nullptr && plus->op == snobol::ast::Operator::add &&
        pow != nullptr && pow->op == snobol::ast::Operator::pow);
}

// A line that starts with `+` or `.` goes on with the line before, blank or
// not, and `;` ends a statement within a line.
template <class Language>
void continued_and_shared_lines(const Language& language) {
  const cursiv::Parser& parser = *language.language.parser;
  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      parser,
      "    S = 'a'\n+       'b'\n.       'c'\n"
      "    T = S ; U = T ;* note\n\n+   V = U\nEND\n");
  const auto* const program = as<snobol::ast::Program>(result.value);
  REQUIRE(program != nullptr && program->lines.size() == 6);
  const auto statement = [&](std::size_t i) {
    return as<snobol::ast::Statement>(program->lines[i]);
  };
  CHECK(statement(0) != nullptr && statement(0)->replacement.size() == 3);
  CHECK(statement(1) != nullptr && statement(1)->replacement.size() == 1);
  CHECK(statement(2) != nullptr && statement(2)->subject->name == "U" &&
        statement(2)->replacement.size() == 1);
  CHECK(as<snobol::ast::CommentLine>(program->lines[3]) != nullptr);
  CHECK(statement(4) != nullptr && statement(4)->subject->name == "V");
  for (const char* const refused :
       {"    S = 'a'\n\n+    'b'\nEND\n", "    S = 'a' ; * note\nEND\n",
        "    * note\nEND\n"})
    CHECK(!parser.parse(refused, cursiv::kNoCancel).diagnostics.empty());
}

void the_sample_parses() {
  const auto language = cursiv::createLanguage<snobol::SnobolCoreServices,
                                               snobol::SnobolSharedCoreServices,
                                               snobol::install_core_module>();
  every_example_parses_clean(language);
  hello_reads_back(language);
  example2_reads_back(language);
  pow_binds_tighter_than_plus(language);
  continued_and_shared_lines(language);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_sample_parses();
  return cursiv::test::report("snobol_grammar_test");
}
