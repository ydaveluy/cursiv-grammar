// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a Program at the root. One
// document's values are also read back, so a converter that silently drops
// or mis-converts a value would still fail this test.

#include <filesystem>
#include <string>

#include "basic/CoreServices.hpp"
#include "basic/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"

namespace {

namespace fs = std::filesystem;
namespace ast = basic::ast;

// hello.bas: `100 PRINT "Hello world"` -- one line, one PRINT statement with
// one string value, nothing more.
void check_hello_values(const ast::Program& program) {
  REQUIRE(program.lines.size() == 1);
  const ast::Line& line = *program.lines[0];
  CHECK(line.name == "100");
  REQUIRE(line.items.size() == 1);
  const ast::Stmt* const stmt = line.items[0]->stmt;
  REQUIRE(stmt != nullptr);
  REQUIRE(stmt->type == &cursiv::kAstTypeTag<ast::PrintStmt>);
  const auto& print = *static_cast<const ast::PrintStmt*>(stmt);
  REQUIRE(print.items.size() == 1);
  REQUIRE(print.items[0]->value->type == &cursiv::kAstTypeTag<ast::StringLit>);
  const auto& str = *static_cast<const ast::StringLit*>(print.items[0]->value);
  CHECK(str.value == "Hello world");
}

// strings.bas: LET, string functions and a naked assignment's RHS all read
// back to the values the source spells.
void check_strings_values(const ast::Program& program) {
  REQUIRE(!program.lines.empty());
  const ast::Line& first = *program.lines[0];
  const ast::Stmt* const stmt = first.items[0]->stmt;
  REQUIRE(stmt != nullptr);
  REQUIRE(stmt->type == &cursiv::kAstTypeTag<ast::AssignStmt>);
  const auto& assign = *static_cast<const ast::AssignStmt*>(stmt);
  REQUIRE(assign.explicitLet);
  REQUIRE(assign.target != nullptr);
  CHECK(assign.target->name == "S");
  CHECK(assign.target->suffix == ast::VarSuffix::dollar);
  REQUIRE(assign.values.size() == 1);
  REQUIRE(assign.values[0]->type == &cursiv::kAstTypeTag<ast::StringLit>);
  const auto& str = *static_cast<const ast::StringLit*>(assign.values[0]);
  CHECK(str.value == "abc123");
}

// Strings with nothing between them and what precedes them, a signed exponent,
// a trailing point and a TO glued to its operands.
void check_compact_spellings(const cursiv::Parser& parser) {
  const auto r = cursiv::test::expectCleanParse(
      parser,
      "10 PRINT C$\" X\"\"Y\":A=8.8E-04:B=40.\n20 FOR I=Q-1TOQ+1:NEXT\n");
  const auto& program = *static_cast<const ast::Program*>(r.value);
  REQUIRE(program.lines.size() == 2);
  REQUIRE(program.lines[0]->items.size() == 3);
  const auto& print =
      *static_cast<const ast::PrintStmt*>(program.lines[0]->items[0]->stmt);
  REQUIRE(print.items.size() == 3);
  CHECK(print.items[1]->separator.empty() && print.items[2]->separator.empty());
  const auto& assign =
      *static_cast<const ast::AssignStmt*>(program.lines[0]->items[1]->stmt);
  CHECK(static_cast<const ast::NumberLit*>(assign.values[0])->value == 8.8e-4);
  const auto& loop =
      *static_cast<const ast::ForStmt*>(program.lines[1]->items[0]->stmt);
  const auto* from = cursiv::ast_cast<ast::BinaryExpr>(loop.from);
  const auto* to = cursiv::ast_cast<ast::BinaryExpr>(loop.to);
  CHECK((from && from->op == ast::Op::sub && to && to->op == ast::Op::add));

  // A string on the next line joins no PRINT.
  const auto apart = parser.parse("10 PRINT A\n\"X\"\n", cursiv::kNoCancel);
  CHECK(!apart.accepted || apart.cst().recovered());
}

// PRINT items side by side when one of them is a string. A keyword is no such
// item, and a number on the next line is that line's.
void check_adjoined_items(const cursiv::Parser& parser) {
  const auto r = cursiv::test::expectCleanParse(
      parser,
      "10 PRINT \"A\"X+Y\"B\"INT(C)\"%\"+D$,\"E\"F(1);\n20 A=5\n"
      "30 PRINT\n40 A=5\n");
  const auto& program = *static_cast<const ast::Program*>(r.value);
  REQUIRE(program.lines.size() == 4);
  const auto& items =
      static_cast<const ast::PrintStmt*>(program.lines[0]->items[0]->stmt)
          ->items;
  REQUIRE(items.size() == 8);
  CHECK(cursiv::ast_cast<ast::StringLit>(items[0]->value));
  CHECK(cursiv::ast_cast<ast::BinaryExpr>(items[1]->value));
  CHECK(cursiv::ast_cast<ast::StringLit>(items[2]->value));
  CHECK(cursiv::ast_cast<ast::FuncCall>(items[3]->value));
  CHECK(cursiv::ast_cast<ast::BinaryExpr>(items[4]->value));
  CHECK(cursiv::ast_cast<ast::StringLit>(items[5]->value));
  CHECK(cursiv::ast_cast<ast::VarRef>(items[6]->value));
  CHECK(items[4]->separator.empty() && items[5]->separator == ",");
  CHECK(items[7]->value == nullptr && items[7]->separator == ";");
  // The value after the string is any expression.
  const auto beside = [&](const std::string& value) {
    const auto text = "10 PRINT \"A\"" + value + "\n20 A=5\n";
    const auto result = cursiv::test::expectCleanParse(parser, text);
    const auto& first =
        *static_cast<const ast::Program*>(result.value)->lines[0];
    const auto& printed =
        static_cast<const ast::PrintStmt*>(first.items[0]->stmt)->items;
    const auto* node = printed.size() == 2 ? printed[1]->value : nullptr;
    const auto* binary = cursiv::ast_cast<ast::BinaryExpr>(node);
    const auto* unary = cursiv::ast_cast<ast::UnaryExpr>(node);
    return binary ? cursiv::ast_cast<ast::VarRef>(binary->left) != nullptr
                  : unary && unary->logicalNot;
  };
  CHECK(beside("X*2") && beside("X-1") && beside("X*NOT(Y)"));
  CHECK(beside("NOT(X)") && beside(" NOT X") && beside(" NOT 5"));
  for (const char* const refused :
       {"10 PRINT \"A\"PRINT \"B\"\n", "10 PRINT \"A\" GOTO\n",
        "10 PRINT \"A\" NOT\n", "10 PRINT \"A\"\nB\n"}) {
    const auto wrong = parser.parse(refused, cursiv::kNoCancel);
    CHECK(!wrong.accepted || wrong.cst().recovered());
  }
}

// `STEP` right before a number is the keyword of its loop; elsewhere it starts
// a name, as `AND` and `OR` do.
void check_words_in_names(const cursiv::Parser& parser) {
  const auto r = cursiv::test::expectCleanParse(
      parser,
      "10 FOR I=1 TO 90STEP10:NEXT\n20 STEP1=5\n30 ORDER=1\n40 ANDY$=\"X\"\n");
  const auto& program = *static_cast<const ast::Program*>(r.value);
  REQUIRE(program.lines.size() == 4);
  const auto& loop =
      *static_cast<const ast::ForStmt*>(program.lines[0]->items[0]->stmt);
  CHECK(static_cast<const ast::NumberLit*>(loop.step)->value == 10.0);
  const auto name = [&](std::size_t line) {
    return static_cast<const ast::AssignStmt*>(
               program.lines[line]->items[0]->stmt)
        ->target->name;
  };
  CHECK(name(1) == "STEP1" && name(2) == "ORDER" && name(3) == "ANDY");
}

// `HPLOT TO` starts at the last point: TO is never a variable there.
void check_plot_to(const cursiv::Parser& parser) {
  const auto r = cursiv::test::expectCleanParse(
      parser, "10 HPLOT TO (X),Y:HPLOT TO -5,3:HPLOT TO(X+1),Y TO 3,4\n");
  const auto& program = *static_cast<const ast::Program*>(r.value);
  REQUIRE(program.lines[0]->items.size() == 3);
  const auto coords = [&](std::size_t item) -> const auto& {
    return static_cast<const ast::PlotPath*>(
               program.lines[0]->items[item]->stmt)
        ->coords;
  };
  REQUIRE((coords(0).size() == 2 && coords(1).size() == 2 &&
           coords(2).size() == 4));
  const auto* name = cursiv::ast_cast<ast::VarRef>(coords(0)[0]);
  CHECK((name && name->name == "X"));
  CHECK(cursiv::ast_cast<ast::UnaryExpr>(coords(1)[0]));
  CHECK(cursiv::ast_cast<ast::BinaryExpr>(coords(2)[0]));
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<basic::BasicCoreServices,
                                               basic::BasicSharedCoreServices,
                                               basic::install_core_module>();

  check_compact_spellings(*language.language.parser);
  check_plot_to(*language.language.parser);
  check_adjoined_items(*language.language.parser);
  check_words_in_names(*language.language.parser);

  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "10 REM note\n20 PRINT 2:REM rest\n30 REM\n");
    const auto& lines = r.valueAs<ast::Program>()->lines;
    REQUIRE(lines.size() == 3);
    REQUIRE(lines[0]->items.size() == 1);
    REQUIRE(lines[1]->items.size() == 2);
    REQUIRE(lines[2]->items.size() == 1);
    const auto* first =
        cursiv::ast_cast<ast::Comment>(lines[0]->items[0]->stmt);
    const auto* last = cursiv::ast_cast<ast::Comment>(lines[1]->items[1]->stmt);
    CHECK((first && first->text == " note"));
    CHECK((last && last->text == " rest"));
    CHECK(cursiv::ast_cast<ast::Comment>(lines[2]->items[0]->stmt));
  }

  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "0010 DATA 0007,2E2,.25,-3,19\n0020 READ X\n");
    const auto& lines = r.valueAs<ast::Program>()->lines;
    REQUIRE(lines.size() == 2);
    CHECK(lines[0]->name == "10" && lines[1]->name == "20");
    REQUIRE(lines[0]->items.size() == 1);
    const auto* data =
        cursiv::ast_cast<ast::DataStmt>(lines[0]->items[0]->stmt);
    REQUIRE(data && data->values.size() == 5);
    const double values[] = {7, 200, 0.25, 3, 19};
    for (std::size_t i = 0; i < data->values.size(); ++i) {
      const auto* number = cursiv::ast_cast<ast::NumberLit>(data->values[i]);
      REQUIRE(number);
      CHECK(number->value == values[i]);
      CHECK(number->negative == (i == 3));
    }
  }

  // jvmBASIC relationalExpression permits one comparison. Parentheses
  // start a fresh expression, while an unparenthesized chain is invalid.
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "10 PRINT (1 < 2) < 3\n");

    const auto bad = language.language.parser->parse("10 PRINT 1 < 2 < 3\n",
                                                     cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }

  // Regression: inspect the semantic payload, not only clean acceptance.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "10 PRINT 1,,2;\n");

    const basic::ast::PrintStmt* print = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* value = cursiv::ast_cast<basic::ast::PrintStmt>(node))
        print = value;
    REQUIRE(print);
    REQUIRE(print->items.size() == 4);
    REQUIRE(print->items[0]->value);
    REQUIRE(!print->items[1]->value);
    CHECK(print->items[1]->separator == ",");
    REQUIRE(print->items[2]->value);
    REQUIRE(!print->items[3]->value);
    CHECK(print->items[3]->separator == ";");
  }

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".bas")
        continue;
      ++count;
      const fs::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<ast::Program>();
      REQUIRE(root != nullptr);

      if (path.filename() == "hello.bas") check_hello_values(*root);
      if (path.filename() == "strings.bas") check_strings_values(*root);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("basic_grammar_test");
}
