// The smoke test of the language: every document under example/ parses
// clean, a few hand-written documents exercise constructs the corpus does
// not, and one parsed tree is read back field by field.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "gvpr/CoreServices.hpp"
#include "gvpr/ast.hpp"

namespace {

using Language =
    cursiv::CoreLanguage<gvpr::GvprCoreServices, gvpr::GvprSharedCoreServices>;

void parse_clean(const Language& language, const std::filesystem::path& path) {
  const std::string text = cursiv::test::readFile(path.string());
  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, path.filename().string());

  const auto* const root = result.valueAs<gvpr::ast::Preds>();
  CHECK(root != nullptr);
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<gvpr::GvprCoreServices,
                               gvpr::GvprSharedCoreServices,
                               gvpr::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "BEGIN { int x = 1; }");

    bool found = false;
    for (const auto* node : audit_result.nodes()) {
      if (const auto* d = cursiv::ast_cast<gvpr::ast::DclItem>(node))
        found = d->name == "x" && d->initOp.has_value() &&
                *d->initOp == gvpr::ast::AssignOp::set;
    }
    CHECK(found);
  }

  const auto language = cursiv::createLanguage<gvpr::GvprCoreServices,
                                               gvpr::GvprSharedCoreServices,
                                               gvpr::install_core_module>();

  int corpusCount = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (entry.path().extension() != ".gvpr") continue;
    ++corpusCount;
    parse_clean(language, entry.path());
  }
  REQUIRE(corpusCount != 0);

  static constexpr const char* kExtras[] = {
      CURSIV_TEST_DIR "/uncommon.gvpr",
  };
  for (const char* const path : kExtras) parse_clean(language, path);

  // Read real values back out of t1.gvpr: N[layer=="(*a*)"], a guarded pred
  // with no action body. The document text must outlive every read: the
  // tree's string_views are slices of it, not owned copies.
  const std::string t1Text = cursiv::test::readFile(
      (std::filesystem::path(CURSIV_EXAMPLE_DIR) / "t1.gvpr").string());
  const cursiv::ParseResult t1 =
      cursiv::test::expectCleanParse(*language.language.parser, t1Text);

  REQUIRE(t1.value);
  REQUIRE(t1.value->type == &cursiv::kAstTypeTag<gvpr::ast::Preds>);

  const auto& preds = *static_cast<const gvpr::ast::Preds*>(t1.value);
  REQUIRE(preds.items.size() == 1);

  const gvpr::ast::Pred* const pred = preds.items[0];
  REQUIRE(pred != nullptr);
  REQUIRE(pred->type == &cursiv::kAstTypeTag<gvpr::ast::GuardedPred>);
  const auto& guarded = *static_cast<const gvpr::ast::GuardedPred*>(pred);
  CHECK(guarded.kind == gvpr::ast::GuardKind::node_);
  REQUIRE(guarded.body == nullptr);
  REQUIRE(guarded.guard != nullptr);
  REQUIRE(guarded.guard->statements.size() == 1);

  const gvpr::ast::Stmt* const stmt = guarded.guard->statements[0];
  REQUIRE(stmt != nullptr);
  REQUIRE(stmt->type == &cursiv::kAstTypeTag<gvpr::ast::ExprStmt>);
  const auto& exprStmt = *static_cast<const gvpr::ast::ExprStmt*>(stmt);
  REQUIRE(exprStmt.expr != nullptr);
  REQUIRE(exprStmt.expr->type == &cursiv::kAstTypeTag<gvpr::ast::Binary>);
  const auto& eq = *static_cast<const gvpr::ast::Binary*>(exprStmt.expr);
  CHECK(eq.op == gvpr::ast::BinOp::eq);
  REQUIRE(eq.left != nullptr);
  REQUIRE(eq.left->type == &cursiv::kAstTypeTag<gvpr::ast::Var>);
  const auto& layer = *static_cast<const gvpr::ast::Var*>(eq.left);
  CHECK(layer.name == "layer");
  REQUIRE(eq.right != nullptr);
  REQUIRE(eq.right->type == &cursiv::kAstTypeTag<gvpr::ast::StringLit>);
  const auto& str = *static_cast<const gvpr::ast::StringLit*>(eq.right);
  CHECK(str.text == "\"(*a*)\"");

  // Only ARGV is a predefined array (`ArrayCall`); a declared array is read
  // with `Var::index`, whose index is a full expression, comma included
  // (Graphviz exparse.y: `ARRAY '[' args ']'`, `DYNAMIC index members`).
  {
    namespace ast = gvpr::ast;
    const std::string text =
        "BEGIN { int a[int]; int x; x = a[1]; x = ARGV[0]; x = a[1, 2]; }";
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    REQUIRE(r.value);
    REQUIRE(r.value->type == &cursiv::kAstTypeTag<ast::Preds>);
    const auto& arrays = *static_cast<const ast::Preds*>(r.value);
    REQUIRE(arrays.items.size() == 1);
    REQUIRE(arrays.items[0]->type == &cursiv::kAstTypeTag<ast::SimplePred>);
    const auto& begin = *static_cast<const ast::SimplePred*>(arrays.items[0]);
    REQUIRE(begin.body != nullptr);
    REQUIRE(begin.body->statements.size() == 5);
    const auto assigned = [&](std::size_t i) -> const ast::Expr* {
      const ast::Stmt* const st = begin.body->statements[i];
      if (st == nullptr || st->type != &cursiv::kAstTypeTag<ast::ExprStmt>)
        return nullptr;
      const ast::Expr* const e = static_cast<const ast::ExprStmt*>(st)->expr;
      if (e == nullptr || e->type != &cursiv::kAstTypeTag<ast::Assign>)
        return nullptr;
      return static_cast<const ast::Assign*>(e)->value;
    };
    const ast::Expr* const declared = assigned(2);
    REQUIRE(declared != nullptr);
    REQUIRE(declared->type == &cursiv::kAstTypeTag<ast::Var>);
    REQUIRE(static_cast<const ast::Var*>(declared)->index != nullptr);
    const ast::Expr* const argv = assigned(3);
    REQUIRE(argv != nullptr);
    REQUIRE(argv->type == &cursiv::kAstTypeTag<ast::ArrayCall>);
    CHECK(static_cast<const ast::ArrayCall*>(argv)->name == "ARGV");
    const ast::Expr* const pair = assigned(4);
    const ast::Expr* const pairIndex =
        pair != nullptr && pair->type == &cursiv::kAstTypeTag<ast::Var>
            ? static_cast<const ast::Var*>(pair)->index
            : nullptr;
    REQUIRE(pairIndex != nullptr);
    CHECK(pairIndex->type == &cursiv::kAstTypeTag<ast::Binary>);
  }

  {
    namespace ast = gvpr::ast;
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, R"gvpr(BEGIN {
      ; int a[]; int x=7;
      a["key"]=1;
      int n=#a;
      x %= 4; x |= 8; x &= 15; x ^= 3; x <<= 1; x >>= 1;
      int shifted=1 << 2;
      string empty=''; string word='hello'; string identity="a\q";
      if (1); else print("yes");
      switch (1) {case 1:;}
      int f(void) {return 1;}
    })gvpr");

    bool array = false, cardinality = false, empty = false, shift = false,
         void_formals = false;
    unsigned compounds = 0;
    bool empty_string = false, single_string = false, identity_escape = false;
    for (const auto* node : result.nodes()) {
      if (const auto* literal = cursiv::ast_cast<ast::StringLit>(node)) {
        empty_string |= literal->text == "''";
        single_string |= literal->text == "'hello'";
        identity_escape |= literal->text == "\"a\\q\"";
      }
      if (const auto* declaration = cursiv::ast_cast<ast::DclItem>(node))
        if (declaration->name == "a")
          array = declaration->isArray && !declaration->keyType;
      if (const auto* count = cursiv::ast_cast<ast::Cardinality>(node))
        cardinality |= count->name == "a";
      if (cursiv::ast_cast<ast::EmptyStmt>(node)) empty = true;
      if (const auto* binary = cursiv::ast_cast<ast::Binary>(node))
        shift |= binary->op == ast::BinOp::lsh;
      if (const auto* function = cursiv::ast_cast<ast::FuncDecl>(node))
        if (function->name == "f") void_formals = function->formals.empty();
      if (const auto* assignment = cursiv::ast_cast<ast::Assign>(node)) {
        if (assignment->op == ast::AssignOp::mod ||
            assignment->op == ast::AssignOp::band ||
            assignment->op == ast::AssignOp::bor ||
            assignment->op == ast::AssignOp::bxor ||
            assignment->op == ast::AssignOp::lsh ||
            assignment->op == ast::AssignOp::rsh)
          ++compounds;
      }
    }
    REQUIRE(array);
    REQUIRE(cardinality);
    REQUIRE(empty);
    REQUIRE(shift);
    REQUIRE(void_formals);
    CHECK(compounds == 6);
    REQUIRE(empty_string);
    REQUIRE(single_string);
    CHECK(identity_escape);
  }

  // The value of an assignment takes a whole conditional. A simple statement
  // ends with `;`, unless a closing bracket follows it.
  {
    namespace ast = gvpr::ast;
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "BEGIN { a = b ? 5 : 7; if (a) b = 1; else b = 2 }");
    bool conditional = false, alternative = false;
    for (const auto* node : result.nodes()) {
      if (const auto* assignment = cursiv::ast_cast<ast::Assign>(node))
        conditional |=
            cursiv::ast_cast<ast::Ternary>(assignment->value) != nullptr;
      if (const auto* branch = cursiv::ast_cast<ast::If>(node))
        alternative |= branch->else_ != nullptr;
    }
    CHECK(conditional);
    CHECK(alternative);
    for (const char* const refused :
         {"BEGIN { a = 1 b = 2; }", "BEGIN { if (a) b = 1 else b = 2; }"})
      CHECK(!language.language.parser->parse(refused, cursiv::kNoCancel)
                 .diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("gvpr_grammar_test");
}
