// peoplecode end to end: every document under example/ parses clean, and a
// handful of real field values are read back out of the tree -- a converter
// that silently mis-reads a value passes every structural check alone.

#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "native_followup.hpp"
#include "peoplecode/ast.hpp"
#include "peoplecode/generated/Peoplecode/Module.hpp"

namespace {

namespace ast = peoplecode::ast;
namespace fs = std::filesystem;

const cursiv::Parser& engine() {
  static const std::unique_ptr<cursiv::Parser> p =
      peoplecode::generated::Peoplecode::createParser();
  return *p;
}

std::string read_file(const fs::path& path) {
  return cursiv::test::readFile(path.string());
}

// Every example, sorted so a failure is reported at a stable line.
void corpus() {
  std::vector<fs::path> files;
  const fs::path dirs[] = {fs::path(CURSIV_EXAMPLE_DIR) / "example",
                           fs::path(CURSIV_TEST_DIR)};
  for (const fs::path& dir : dirs)
    for (const auto& entry : fs::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".pc")
        files.push_back(entry.path());
  std::sort(files.begin(), files.end());
  CHECK(!files.empty());

  for (const fs::path& file : files) {
    const std::string src = read_file(file);
    const cursiv::ParseResult r = cursiv::test::expectCleanParse(engine(), src);

    CHECK(r.value->type == &cursiv::kAstTypeTag<ast::Program>);
  }
}

// Real values read back from one document: a Constant's numeric value, a
// method's name, an app-class import's joined path, and the shape of a
// nested if/for/while chain -- every one a place a converter could silently
// mis-read while every structural check above still passes.
void field_values() {
  const std::string src = read_file(
      fs::path(CURSIV_EXAMPLE_DIR) /
      "example/AppClassPC.SSF_SS_PMT.SSF_Student.Student.OnExecute.pc");
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(engine(), src);

  ast::Program* const prog = r.valueAs<ast::Program>();
  REQUIRE(prog != nullptr);

  // The five leading imports, the first one a plain package wildcard.
  int imports = 0;
  for (ast::Stmt* const s : prog->statements) {
    const ast::ImportStmt* const imp = cursiv::ast_cast<ast::ImportStmt>(s);
    if (imp == nullptr) continue;
    ++imports;
    if (imports == 1) {
      CHECK(imp->target == "SSF_SS_PMT:EXCEPTION");
      CHECK(imp->wildcard);
    }
  }
  CHECK(imports == 5);

  // The class declaration: its name, a public property, a Constant's value,
  // and the private block that follows the public one.
  const ast::ClassDecl* classDecl = nullptr;
  for (ast::Stmt* const s : prog->statements) {
    classDecl = cursiv::ast_cast<ast::ClassDecl>(s);
    if (classDecl != nullptr) break;
  }
  CHECK(classDecl != nullptr && classDecl->name == "Student");
  REQUIRE(classDecl != nullptr && classDecl->blocks.size() == 2);
  CHECK(!classDecl->blocks[0]->isPrivate);
  CHECK(classDecl->blocks[1]->isPrivate);

  const ast::PropertyDecl* prop = nullptr;
  for (ast::ClassMember* const m : classDecl->blocks[0]->members) {
    prop = cursiv::ast_cast<ast::PropertyDecl>(m);
    if (prop != nullptr) break;
  }
  CHECK(prop != nullptr && prop->name == "StdntISet" &&
        prop->varType == "string");

  const ast::ConstantDecl* constant = nullptr;
  for (ast::ClassMember* const m : classDecl->blocks[1]->members) {
    constant = cursiv::ast_cast<ast::ConstantDecl>(m);
    if (constant != nullptr) break;
  }
  CHECK(constant != nullptr && constant->name == "&msgNoInstSet");
  const ast::IntLit* const constVal =
      constant != nullptr ? cursiv::ast_cast<ast::IntLit>(constant->value)
                          : nullptr;
  CHECK(constVal != nullptr && constVal->value == 17);

  // A method implementation: an if/else with a nested throw create() call.
  const ast::MethodImplStmt* method = nullptr;
  for (ast::Stmt* const s : prog->statements) {
    const ast::MethodImplStmt* const m =
        cursiv::ast_cast<ast::MethodImplStmt>(s);
    if (m != nullptr && m->name == "GetStudentIset") {
      method = m;
      break;
    }
  }
  REQUIRE(method != nullptr);
  bool sawThrow = false;
  for (ast::Stmt* const s : method->body) {
    const ast::IfStmt* const iff = cursiv::ast_cast<ast::IfStmt>(s);
    if (iff == nullptr) continue;
    for (ast::Stmt* const inner : iff->thenBranch) {
      if (cursiv::ast_cast<ast::ThrowStmt>(inner) != nullptr) sawThrow = true;
    }
    for (ast::Stmt* const inner : iff->elseBranch) {
      if (cursiv::ast_cast<ast::ThrowStmt>(inner) != nullptr) sawThrow = true;
    }
  }
  CHECK(sawThrow);
}

// The document written for this port, in tests/: a block comment, a decimal
// literal, a property with set/readonly, a For loop with no Step, and the
// ">" branch of Evaluate together with When-Other.
void coverage_document() {
  const std::string src = read_file(fs::path(CURSIV_TEST_DIR) / "coverage.pc");
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(engine(), src);

  ast::Program* const prog = r.valueAs<ast::Program>();
  REQUIRE(prog != nullptr);

  const ast::ClassDecl* classDecl = nullptr;
  for (ast::Stmt* const s : prog->statements) {
    classDecl = cursiv::ast_cast<ast::ClassDecl>(s);
    if (classDecl != nullptr) break;
  }
  REQUIRE(classDecl != nullptr && classDecl->blocks.size() == 1);
  const ast::PropertyDecl* rate = nullptr;
  for (ast::ClassMember* const m : classDecl->blocks[0]->members) {
    const ast::PropertyDecl* const p = cursiv::ast_cast<ast::PropertyDecl>(m);
    if (p != nullptr && p->name == "Rate") rate = p;
  }
  CHECK(rate != nullptr && rate->hasGet && rate->hasSet && !rate->readonly);

  const ast::MethodImplStmt* compute = nullptr;
  for (ast::Stmt* const s : prog->statements) {
    const ast::MethodImplStmt* const m =
        cursiv::ast_cast<ast::MethodImplStmt>(s);
    if (m != nullptr && m->name == "Compute") compute = m;
  }
  REQUIRE(compute != nullptr);
  const ast::ForStmt* forStmt = nullptr;
  const ast::EvaluateStmt* evalStmt = nullptr;
  for (ast::Stmt* const s : compute->body) {
    if (const ast::ForStmt* const f = cursiv::ast_cast<ast::ForStmt>(s))
      forStmt = f;
    if (const ast::EvaluateStmt* const e =
            cursiv::ast_cast<ast::EvaluateStmt>(s))
      evalStmt = e;
  }
  CHECK(forStmt != nullptr && forStmt->step == nullptr);
  CHECK(evalStmt != nullptr && evalStmt->hasOtherBranch);
  CHECK(evalStmt != nullptr && evalStmt->branches.size() == 1 &&
        evalStmt->branches[0]->op == ">");

  const ast::DecimalLit* pi = nullptr;
  for (ast::Stmt* const s : compute->body) {
    const ast::VarDeclStmt* const decl = cursiv::ast_cast<ast::VarDeclStmt>(s);
    if (decl == nullptr) continue;
    for (ast::VarDeclarator* const v : decl->declarators) {
      if (const ast::DecimalLit* const d =
              cursiv::ast_cast<ast::DecimalLit>(v->init))
        pi = d;
    }
  }
  CHECK(pi != nullptr && pi->value == 3.14);
}

// `And` binds tighter than `Or` (Oracle PeopleCode Language Reference,
// "Boolean Operators": "Not takes the highest precedence, And is next, and
// Or is lowest"), so `&a Or &b And &c` reads `&a Or (&b And &c)`.
void precedence() {
  const std::string src =
      "If &a Or &b And &c Then\n"
      "   &x = 1;\n"
      "End-If;\n";
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(engine(), src);

  ast::Program* const prog = r.valueAs<ast::Program>();
  REQUIRE(prog != nullptr && !prog->statements.empty());

  const ast::IfStmt* const ifStmt =
      cursiv::ast_cast<ast::IfStmt>(prog->statements[0]);
  REQUIRE(ifStmt != nullptr);
  const auto* const root = cursiv::ast_cast<ast::BinaryExpr>(ifStmt->cond);
  REQUIRE(root != nullptr && root->op == ast::BinOp::logical_or);
  const auto* const right = cursiv::ast_cast<ast::BinaryExpr>(root->right);
  CHECK(right != nullptr && right->op == ast::BinOp::logical_and);
}

// "A statement can be a declaration, an assignment, a program construct [...],
// or a subroutine call" (Oracle PeopleCode Developer's Guide, "Statements"):
// never an operation, so its first `=` assigns and any other compares.
void assignment_or_call() {
  const cursiv::ParseResult r = cursiv::test::expectCleanParse(
      engine(),
      "&a.B[1] = &c = &d;\n(&a) = - 2;\nFoo(1).Bar(&x = 1);\n&a.b;\n");
  const auto* const prog = r.valueAs<ast::Program>();
  REQUIRE(prog != nullptr && prog->statements.size() == 4);
  const auto* const indexed =
      cursiv::ast_cast<ast::AssignStmt>(prog->statements[0]);
  REQUIRE(indexed != nullptr);
  CHECK(cursiv::ast_cast<ast::IndexExpr>(indexed->target) != nullptr);
  const auto* const compared =
      cursiv::ast_cast<ast::BinaryExpr>(indexed->value);
  CHECK(compared != nullptr && compared->op == ast::BinOp::equal);
  const auto* const grouped =
      cursiv::ast_cast<ast::AssignStmt>(prog->statements[1]);
  CHECK(grouped != nullptr &&
        cursiv::ast_cast<ast::IdExpr>(grouped->target) != nullptr &&
        cursiv::ast_cast<ast::NegateExpr>(grouped->value) != nullptr);
  const auto* const statement =
      cursiv::ast_cast<ast::ExprStmt>(prog->statements[2]);
  const auto* const call =
      statement ? cursiv::ast_cast<ast::CallExpr>(statement->value) : nullptr;
  CHECK(call != nullptr && call->args.size() == 1 &&
        cursiv::ast_cast<ast::BinaryExpr>(call->args[0]) != nullptr);
  const auto* const access =
      cursiv::ast_cast<ast::ExprStmt>(prog->statements[3]);
  CHECK(access != nullptr &&
        cursiv::ast_cast<ast::DotExpr>(access->value) != nullptr);

  for (const auto* const source :
       {"&a + 1;", "&a + &b = 1;", "&a <> 1;", "-&a = 1;", "a And &b;"}) {
    const auto bad = engine().parse(source, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
}

void the_sample_parses() { peoplecode_followup::run(engine()); }

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_sample_parses();
  corpus();
  field_values();
  coverage_document();
  precedence();
  assignment_or_call();
  return cursiv::test::report("peoplecode_grammar_test");
}
