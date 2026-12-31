// Matlab end to end: what the grammar takes and refuses at the CST, the
// whole example/ corpus parsed clean, and a few AST members read back so a
// converter that silently mis-reads a value would be caught too.

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "cell_cases.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "function_handle_cases.hpp"
#include "matlab/CoreServices.hpp"
#include "matlab/ast.hpp"
#include "matlab/generated/Matlab/Module.hpp"
#include "row_call_cases.hpp"
#include "row_sign_cases.hpp"

namespace {

namespace ast = matlab::ast;
namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      matlab::generated::Matlab::createParser();
  return *p;
}

const cursiv::AstReflection& reflection() {
  static const std::unique_ptr<cursiv::AstReflection> r =
      matlab::generated::Matlab::createAstReflection();
  return *r;
}

// The membership probe: the engine repairs by default, and what this suite
// pins is what the grammar refuses.
bool accepts(std::string_view text) {
  const cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  return r.accepted && !r.cst().recovered();
}

template <class T>
T* as(cursiv::AstNode* n) {
  return (n != nullptr && reflection().isInstance(*n, &cursiv::kAstTypeTag<T>))
             ? static_cast<T*>(n)
             : nullptr;
}

cursiv::ParseResult build(std::string_view text) {
  cursiv::ParseResult r = engine().parse(text, cursiv::kNoCancel);
  CHECK(r.accepted);
  return r;
}

void accepted_texts() {
  CHECK(accepts("x = 1\n"));
  CHECK(accepts("x = 1;\n"));
  CHECK(accepts("x = 1,\n"));
  CHECK(accepts("1 + 2\n"));
  CHECK(accepts("\n"));  // a bare separator is a valid, empty statement
  CHECK(accepts(""));    // statement_list is optional
  // Literals.
  CHECK(accepts("x = 1.5\n"));
  CHECK(accepts("x = 1.5e10\n"));
  CHECK(accepts("x = 1.5E+10\n"));
  CHECK(accepts("x = 'a string'\n"));
  CHECK(accepts("x = 'it''s quoted'\n"));
  // Matrices, every separator, mixed and adjacent.
  CHECK(accepts("x = []\n"));
  CHECK(accepts("x = [1, 2, 3]\n"));
  CHECK(accepts("x = [1 2 3]\n"));
  CHECK(accepts("x = [1, 2; 3, 4]\n"));
  CHECK(accepts("x = [1, 2\n3, 4]\n"));
  // Indexing and calls share one syntax.
  CHECK(accepts("y = x(1)\n"));
  CHECK(accepts("y = x(1, 2)\n"));
  CHECK(accepts("y = x(:)\n"));
  CHECK(accepts("y = x(1:2, :)\n"));
  // The operator ladder, one of each.
  CHECK(accepts("x = 1 * 2 / 3 \\ 4 ^ 5\n"));
  CHECK(accepts("x = 1 .* 2 ./ 3 .\\ 4 .^ 5\n"));
  CHECK(accepts("x = 1 + 2 - 3\n"));
  CHECK(accepts("x = 1 < 2\n"));
  CHECK(accepts("x = 1 > 2\n"));
  CHECK(accepts("x = 1 <= 2\n"));
  CHECK(accepts("x = 1 >= 2\n"));
  CHECK(accepts("x = 1 == 2\n"));
  CHECK(accepts("x = 1 ~= 2\n"));
  CHECK(accepts("x = 1 & 2\n"));
  CHECK(accepts("x = 1 | 2\n"));
  CHECK(accepts("x = 1:5\n"));
  CHECK(accepts("x = 1:2:9\n"));
  // Unary and postfix.
  CHECK(accepts("x = -1\n"));
  CHECK(accepts("x = +1\n"));
  CHECK(accepts("x = ~1\n"));
  CHECK(accepts("x = a'\n"));
  CHECK(accepts("x = a .'\n"));
  // Statements.
  CHECK(accepts("global a b c\n"));
  CHECK(accepts("clear a b\n"));
  CHECK(accepts("if a\nb = 1;\nend\n"));
  CHECK(accepts("if a\nb = 1;\nelse\nc = 2;\nend\n"));
  CHECK(accepts("if a\nb = 1;\nelseif c\nd = 2;\nend\n"));
  CHECK(accepts("if a\nb = 1;\nelseif c\nd = 2;\nelse\ne = 3;\nend\n"));
  CHECK(accepts("while a\nb = 1;\nend\n"));
  CHECK(accepts("for i = 1:5\nb = i;\nend\n"));
  CHECK(accepts("for (i = 1:5)\nb = i;\nend\n"));
  CHECK(accepts("while a\nbreak;\nend\n"));
  CHECK(accepts("while a\nreturn;\nend\n"));
  // Assignment targets beyond a bare name.
  CHECK(accepts("x(1) = 2\n"));
  CHECK(accepts("(x) = 2\n"));
}

void refused_texts() {
  CHECK(!accepts("x = \n"));  // no right-hand side
  // A line break right after the header is itself a valid (empty) body
  // statement, so an empty-looking body needs no separator at all to fail.
  CHECK(!accepts("if a end\n"));
  CHECK(!accepts("while a end\n"));
  CHECK(!accepts("x = (1\n"));  // unbalanced parenthesis
  CHECK(accepts("x()\n"));      // native zero-argument function call
  CHECK(!accepts("x = 'unterminated\n"));
  CHECK(accepts("x = .5\n"));  // native fractional literal
}

void operator_precedence() {
  // `1 + 2 * 3` is `1 + (2 * 3)`: multiplicative is the tighter level.
  cursiv::ParseResult r = build("x = 1 + 2 * 3\n");
  ast::AssignStmt* const assign =
      as<ast::AssignStmt>(r.valueAs<ast::File>()->statements[0]);
  CHECK(assign != nullptr);
  ast::BinaryExpr* const add =
      assign != nullptr ? as<ast::BinaryExpr>(assign->value) : nullptr;
  CHECK(add != nullptr && add->op == ast::Operator::add);
  ast::BinaryExpr* const mul =
      add != nullptr ? as<ast::BinaryExpr>(add->right) : nullptr;
  CHECK(mul != nullptr && mul->op == ast::Operator::multiply);

  // A left level folds left: `1 - 2 - 3` is `(1 - 2) - 3`.
  cursiv::ParseResult l = build("x = 1 - 2 - 3\n");
  ast::AssignStmt* const la =
      as<ast::AssignStmt>(l.valueAs<ast::File>()->statements[0]);
  ast::BinaryExpr* const outer =
      la != nullptr ? as<ast::BinaryExpr>(la->value) : nullptr;
  CHECK(outer != nullptr && outer->op == ast::Operator::subtract &&
        as<ast::BinaryExpr>(outer->left) != nullptr &&
        as<ast::NumberLit>(outer->right) != nullptr);

  // The range operator binds looser than addition: `1:2+3` is `1:(2+3)`.
  cursiv::ParseResult ra = build("x = 1:2+3\n");
  ast::AssignStmt* const rassign =
      as<ast::AssignStmt>(ra.valueAs<ast::File>()->statements[0]);
  ast::BinaryExpr* const range =
      rassign != nullptr ? as<ast::BinaryExpr>(rassign->value) : nullptr;
  CHECK(range != nullptr && range->op == ast::Operator::range);
  CHECK(range != nullptr && as<ast::BinaryExpr>(range->right) != nullptr);

  // Power binds tighter than multiplication: `2 + 3 * 2 ^ 2` is
  // `2 + (3 * (2 ^ 2))`.
  cursiv::ParseResult p = build("x = 2 + 3 * 2 ^ 2\n");
  ast::AssignStmt* const pAssign =
      as<ast::AssignStmt>(p.valueAs<ast::File>()->statements[0]);
  ast::BinaryExpr* const pAdd =
      pAssign != nullptr ? as<ast::BinaryExpr>(pAssign->value) : nullptr;
  CHECK(pAdd != nullptr && pAdd->op == ast::Operator::add);
  ast::BinaryExpr* const pMul =
      pAdd != nullptr ? as<ast::BinaryExpr>(pAdd->right) : nullptr;
  CHECK(pMul != nullptr && pMul->op == ast::Operator::multiply);
  ast::BinaryExpr* const pPow =
      pMul != nullptr ? as<ast::BinaryExpr>(pMul->right) : nullptr;
  CHECK(pPow != nullptr && pPow->op == ast::Operator::power);

  // Colon binds tighter than a relational operator: `a < 1:5` is
  // `a < (1:5)`, never `(a < 1):5`.
  cursiv::ParseResult c = build("x = a < 1:5\n");
  ast::AssignStmt* const cAssign =
      as<ast::AssignStmt>(c.valueAs<ast::File>()->statements[0]);
  ast::BinaryExpr* const cLess =
      cAssign != nullptr ? as<ast::BinaryExpr>(cAssign->value) : nullptr;
  CHECK(cLess != nullptr && cLess->op == ast::Operator::less);
  ast::BinaryExpr* const cRange =
      cLess != nullptr ? as<ast::BinaryExpr>(cLess->right) : nullptr;
  CHECK(cRange != nullptr && cRange->op == ast::Operator::range);

  // Relational and equality operators are one precedence tier, so they fold
  // left like any other same-tier run: `1 == 2 < 3` is `(1 == 2) < 3`.
  cursiv::ParseResult e = build("x = 1 == 2 < 3\n");
  ast::AssignStmt* const eAssign =
      as<ast::AssignStmt>(e.valueAs<ast::File>()->statements[0]);
  ast::BinaryExpr* const eLess =
      eAssign != nullptr ? as<ast::BinaryExpr>(eAssign->value) : nullptr;
  CHECK(eLess != nullptr && eLess->op == ast::Operator::less);
  ast::BinaryExpr* const eEqual =
      eLess != nullptr ? as<ast::BinaryExpr>(eLess->left) : nullptr;
  CHECK(eEqual != nullptr && eEqual->op == ast::Operator::equal);
}

void index_args_and_colon() {
  cursiv::ParseResult r = build("y = x(1:2, :)\n");
  ast::AssignStmt* const assign =
      as<ast::AssignStmt>(r.valueAs<ast::File>()->statements[0]);
  ast::IndexExpr* const idx =
      assign != nullptr ? as<ast::IndexExpr>(assign->value) : nullptr;
  REQUIRE(idx != nullptr && idx->name == "x" && idx->args.size() == 2);
  CHECK(!idx->args[0]->all && idx->args[0]->value != nullptr);
  CHECK(idx->args[1]->all && idx->args[1]->value == nullptr);
}

void signed_matrix_columns() {
  // MathWorks' squarebrackets and creating-and-concatenating-matrices
  // examples retain a signed last column; it is not binary subtraction.
  struct Case {
    const char* source;
    const char* target;
    std::vector<std::vector<int>> rows;
  };
  const Case cases[] = {
      {"X = [10 12 -3];\n", "X", {{10, 12, -3}}},
      {"A = [12 62 93 -8];\n", "A", {{12, 62, 93, -8}}},
      {"A = [12 62; 93 -8];\n", "A", {{12, 62}, {93, -8}}},
  };
  for (const auto& test : cases) {
    cursiv::ParseResult result =
        cursiv::test::expectCleanParse(engine(), test.source, test.source);
    const auto* file = result.valueAs<ast::File>();
    CHECK(file);
    const auto* assignment = file && !file->statements.empty()
                                 ? as<ast::AssignStmt>(file->statements[0])
                                 : nullptr;
    const auto* target =
        assignment ? as<ast::Ident>(assignment->target) : nullptr;
    const auto* matrix =
        assignment ? as<ast::ArrayLit>(assignment->value) : nullptr;
    CHECK(target && target->name == test.target);
    CHECK(matrix && matrix->rows.size() == test.rows.size());
    if (!matrix || matrix->rows.size() != test.rows.size()) continue;
    for (std::size_t rowIndex = 0; rowIndex < test.rows.size(); ++rowIndex) {
      const auto* row = matrix->rows[rowIndex];
      const auto& expected = test.rows[rowIndex];

      CHECK(row && row->elements.size() == expected.size());
      if (!row || row->elements.size() != expected.size()) continue;
      for (std::size_t column = 0; column < expected.size(); ++column) {
        const int value = expected[column];
        const auto* unary = as<ast::UnaryExpr>(row->elements[column]);
        const auto* number =
            value < 0 ? (unary ? as<ast::NumberLit>(unary->operand) : nullptr)
                      : as<ast::NumberLit>(row->elements[column]);
        CHECK(value >= 0 || (unary && unary->op == "-"));
        CHECK(number && !number->imaginary &&
              number->value == (value < 0 ? -value : value));
      }
    }
  }
}

// A line break not immediately after a header or before `end`/`elseif`/
// `else` closes the statement in front of it rather than standing as its
// own: written this way, every clause holds exactly the statement it names.
void if_elseif_else_shape() {
  cursiv::ParseResult r =
      build("if a b = 1; elseif c d = 2; elseif e f = 3; else g = 4; end\n");
  ast::IfStmt* const ifs =
      as<ast::IfStmt>(r.valueAs<ast::File>()->statements[0]);
  CHECK(ifs != nullptr && ifs->thenBody.size() == 1 &&
        ifs->elseIfs.size() == 2 && ifs->elseBody.size() == 1);
}

std::string load_example(const fs::path& path) {
  return cursiv::test::readFile(path.string());
}

// Every document under example/ parses clean: no repair, no diagnostic, and
// the root is a File. A converter that silently refuses would still leave
// `recovered()` false and the root type right, so the diagnostics list is
// checked on its own.
void corpus() {
  std::size_t seen = 0;
  for (const fs::path& dir :
       {fs::path(CURSIV_EXAMPLE_DIR) / "example", fs::path(CURSIV_TEST_DIR)}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (entry.path().extension() != ".matlab") continue;
      ++seen;
      const std::string src = load_example(entry.path());
      CHECK(!src.empty());
      const cursiv::ParseResult r =
          cursiv::test::expectCleanParse(engine(), src);

      CHECK(r.valueAs<ast::File>() != nullptr);
    }
  }
  CHECK(seen == 6);
}

// A few real field values, read back out of one document, so a converter
// silently returning the wrong value would fail this even though the
// structural checks above would not notice.
void field_values_from_control_flow() {
  const fs::path path = fs::path(CURSIV_TEST_DIR) / "control_flow.matlab";
  const std::string src = load_example(path);
  CHECK(!src.empty());
  const cursiv::ParseResult r = build(src);
  ast::File* const file = r.valueAs<ast::File>();
  REQUIRE(file != nullptr);

  ast::GlobalStmt* const g = as<ast::GlobalStmt>(file->statements[0]);
  CHECK(g != nullptr && g->names.size() == 3 && g->names[0] == "a" &&
        g->names[1] == "b" && g->names[2] == "c");

  ast::ClearStmt* const c = as<ast::ClearStmt>(file->statements[1]);
  CHECK(c != nullptr && c->names.size() == 2 && c->names[0] == "x" &&
        c->names[1] == "y");

  // The first `for`: the classic header, no parentheses.
  ast::ForStmt* forStmt = nullptr;
  for (ast::Statement* s : file->statements) {
    forStmt = as<ast::ForStmt>(s);
    if (forStmt != nullptr) break;
  }
  CHECK(forStmt != nullptr && forStmt->var == "i");
  CHECK(forStmt != nullptr && as<ast::BinaryExpr>(forStmt->range) != nullptr);
}

void the_examples_parse() {
  matlab_handles_cases::run(engine(), reflection());
  matlab_cells_cases::run(engine(), reflection());
  matlab_row_sign_cases::run(engine(), reflection());
  matlab_row_call_cases::run(engine(), reflection());
  {
    const auto result = cursiv::test::expectCleanParse(
        engine(), "x = [1,2;3,4]\ny = [5 6\n7 8]\nt = x'\n");

    int matrices = 0;
    for (const auto* node : result.nodes())
      if (const auto* a = cursiv::ast_cast<ast::ArrayLit>(node)) {
        CHECK(a->rows.size() == 2);
        CHECK(a->rows[0]->elements.size() == 2 &&
              a->rows[1]->elements.size() == 2);
        ++matrices;
      }
    CHECK(matrices == 2);
  }

  for (const auto source :
       {"x=.5; y=1.; z=2e-3;", "x=1i; y=2.5j;", "x=1.*2;", "x=2^-1;", "x=-2^2;",
        "x=--2;", "x=1 && 2 || 3;", "% comment\nx=1+... ignored\n2",
        "function [a,b]=pair(x,~)\na=x; b=x+1;\nend\n",
        "function f()\nreturn\n"})
    CHECK(accepts(source));
  for (const auto source : {"function=1;", "end=1;", "x=1e2.5;"})
    CHECK(!accepts(source));
  {
    const auto r = cursiv::test::expectCleanParse(
        engine(), "a=-2^2; b=2^-1; c=2^3^4; d=2^3'; e=1.*2; f=2j;");
    const auto* root = r.valueAs<ast::File>();
    CHECK(root && root->statements.size() == 6);
    if (root && root->statements.size() == 6) {
      const auto value = [&](unsigned i) {
        auto* a = cursiv::ast_cast<ast::AssignStmt>(root->statements[i]);
        return a ? a->value : nullptr;
      };
      const auto* u = cursiv::ast_cast<ast::UnaryExpr>(value(0));
      CHECK(u && cursiv::ast_cast<ast::BinaryExpr>(u->operand));
      const auto* p = cursiv::ast_cast<ast::BinaryExpr>(value(1));
      CHECK(p && cursiv::ast_cast<ast::UnaryExpr>(p->right));
      const auto* left = cursiv::ast_cast<ast::BinaryExpr>(value(2));
      CHECK(left && cursiv::ast_cast<ast::BinaryExpr>(left->left));
      const auto* post = cursiv::ast_cast<ast::PostfixOpExpr>(value(3));
      CHECK(post && cursiv::ast_cast<ast::BinaryExpr>(post->operand));
      const auto* mul = cursiv::ast_cast<ast::BinaryExpr>(value(4));
      CHECK(mul && mul->op == ast::Operator::ewise_multiply);
      const auto* imaginary = cursiv::ast_cast<ast::NumberLit>(value(5));
      CHECK(imaginary && imaginary->imaginary && imaginary->value == 2);
    }
  }
  {
    const auto r = engine().parse(
        "function [a,b]=pair(x,~)\na=x; b=x+1;\nend\n", cursiv::kNoCancel);
    const auto* root = r.valueAs<ast::File>();
    const auto* f =
        root && !root->statements.empty()
            ? cursiv::ast_cast<ast::FunctionDef>(root->statements[0])
            : nullptr;
    CHECK(f && f->name == "pair" && f->outputs.size() == 2 &&
          f->parameters.size() == 2 && f->parameters[1] == "~");
  }
}

// Field access, `end` in an index, ignored outputs and command syntax.
void accesses_outputs_and_commands() {
  cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(),
      "a.b(2).c = s.(n)\n[~, jj] = max(x)\ny = x(end-1)\nhold on\n"
      "v = [s.a (1)]\n");
  auto& file = *r.valueAs<ast::File>();
  REQUIRE(file.statements.size() == 5);

  auto* field = as<ast::AssignStmt>(file.statements[0]);
  REQUIRE(field);
  auto* c = as<ast::MemberExpr>(field->target);
  REQUIRE(c && c->name == "c");
  auto* call = as<ast::SubscriptExpr>(c->object);
  REQUIRE(call && !call->braces && call->args.size() == 1);
  CHECK(as<ast::MemberExpr>(call->object) != nullptr);
  auto* dynamic = as<ast::MemberExpr>(field->value);
  CHECK(dynamic && dynamic->name.empty() &&
        as<ast::Ident>(dynamic->dynamicName) != nullptr);

  auto* outputs = as<ast::AssignStmt>(file.statements[1]);
  REQUIRE(outputs);
  auto* list = as<ast::ArrayLit>(outputs->target);
  REQUIRE(list && list->rows.size() == 1 &&
          list->rows[0]->elements.size() == 2);
  CHECK(as<ast::IgnoredOutput>(list->rows[0]->elements[0]) != nullptr);

  auto* last = as<ast::AssignStmt>(file.statements[2]);
  REQUIRE(last);
  auto* index = as<ast::IndexExpr>(last->value);
  REQUIRE(index && index->args.size() == 1);
  auto* before = as<ast::BinaryExpr>(index->args[0]->value);
  CHECK(before && as<ast::EndExpr>(before->left) != nullptr);

  auto* command = as<ast::CommandStmt>(file.statements[3]);
  CHECK(command && command->name == "hold" && command->args.size() == 1 &&
        command->args[0] == "on");

  // In a row, a gap before '(' starts a column after a field too.
  auto* row = as<ast::AssignStmt>(file.statements[4]);
  REQUIRE(row);
  auto* columns = as<ast::ArrayLit>(row->value);
  CHECK(columns && columns->rows[0]->elements.size() == 2);

  const auto language = cursiv::createLanguage<matlab::MatlabCoreServices,
                                               matlab::MatlabSharedCoreServices,
                                               matlab::install_core_module>();
  for (const auto* source :
       {"(x) = 2;\n", "s.(k){i}.name = x;\n", "[a b] = f();\n",
        "[a, b,] = f();\n", "[~ b] = f();\n", "x = [~a ~b];\n",
        "[~, a(2), b{k}, s.field] = f();\n",
        "m = [1 2; 3 4;]; c = {a; b;};\n"}) {
    cursiv::test::expectCleanParse(engine(), source, source);
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  for (const auto* source :
       {"1 = x;\n", "'hello' = x;\n", "A' = x;\n", "(a+b) = x;\n",
        "@f = x;\n", "{a, b} = f();\n", "[] = f();\n", "[a;b] = f();\n",
        "[a + b, c] = f();\n", "[a, 2] = f();\n", "[[a], b] = f();\n"})
    CHECK(!accepts(source));

  for (const auto* source : {"x = end;\n", "x = [~, 1];\n"}) {
    const auto checked =
        cursiv::test::validationHelper(language.language, source);
    CHECK(checked.diagnostics.size() == 1);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  accepted_texts();
  refused_texts();
  operator_precedence();
  index_args_and_colon();
  signed_matrix_columns();
  if_elseif_else_shape();
  corpus();
  field_values_from_control_flow();
  accesses_outputs_and_commands();
  return cursiv::test::report("matlab_grammar_test");
}
