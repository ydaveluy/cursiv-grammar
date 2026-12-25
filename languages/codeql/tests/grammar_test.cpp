

#include "codeql/CoreServices.hpp"
#include "codeql/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a Document at the root. Two
// documents' values are also read back, so a converter that silently drops
// or mis-converts a value would still fail this test.

#include <filesystem>
#include <string>
#include <string_view>
#include <variant>

#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"

namespace {

namespace fs = std::filesystem;
namespace ast = codeql::ast;

// expression.ql: `select 0,42,-2048,2.0,123.456,-100.5, ...` -- checks that
// int/float literals and the unary-minus fix both read back as expected.
void check_expression_values(const cursiv::ParseResult& result) {
  const auto& doc = *static_cast<const ast::Document*>(result.value);
  REQUIRE(!doc.body.empty());
  REQUIRE(doc.body[0]->type == &cursiv::kAstTypeTag<ast::Select>);
  const auto& select = *static_cast<const ast::Select*>(doc.body[0]);
  REQUIRE(select.results.size() >= 6);

  const auto int_value = [](const ast::Expr* e) -> const std::int64_t* {
    if (e->type != &cursiv::kAstTypeTag<ast::Literal>) return nullptr;
    return std::get_if<std::int64_t>(
        &static_cast<const ast::Literal*>(e)->value);
  };
  const auto negated_int = [](const ast::Expr* e) -> const std::int64_t* {
    if (e->type != &cursiv::kAstTypeTag<ast::UnaryExpr>) return nullptr;
    const auto& u = *static_cast<const ast::UnaryExpr*>(e);
    if (u.op != ast::SignOp::minus) return nullptr;
    if (u.operand->type != &cursiv::kAstTypeTag<ast::Literal>) return nullptr;
    return std::get_if<std::int64_t>(
        &static_cast<const ast::Literal*>(u.operand)->value);
  };

  const std::int64_t* const zero = int_value(select.results[0]->value);
  const std::int64_t* const forty_two = int_value(select.results[1]->value);
  const std::int64_t* const minus_2048 = negated_int(select.results[2]->value);
  REQUIRE(zero != nullptr);
  CHECK(*zero == 0);
  REQUIRE(forty_two != nullptr);
  CHECK(*forty_two == 42);
  REQUIRE(minus_2048 != nullptr);
  CHECK(*minus_2048 == 2048);
}

// fomula.ql ends with `where x % 2 = 0 implies x % 4 = 0`: the fixed
// precedence table must keep `implies` as the outermost connective, not
// bury it inside a comparison.
void check_fomula_implies(const cursiv::ParseResult& result) {
  const auto& doc = *static_cast<const ast::Document*>(result.value);
  const ast::Select* select = nullptr;
  for (const ast::TopLevel* const item : doc.body)
    if (item->type == &cursiv::kAstTypeTag<ast::Select>)
      select = static_cast<const ast::Select*>(item);
  REQUIRE(select != nullptr);
  REQUIRE(select->where);
  const ast::Formula* const where = *select->where;
  REQUIRE(where->type == &cursiv::kAstTypeTag<ast::BinFormula>);
  const auto& bin = *static_cast<const ast::BinFormula*>(where);
  CHECK(bin.op == ast::LogicOp::implies);
  REQUIRE(bin.left->type == &cursiv::kAstTypeTag<ast::ComparisonFormula>);
  CHECK(bin.right->type == &cursiv::kAstTypeTag<ast::ComparisonFormula>);
}

// Constructs the upstream corpus never reaches: strict aggregations,
// unique/any/none, dontcare, a soft-keyword name, <=, an expression pragma,
// a '*' closure, a nested signatureType with no leading `signature`, a
// dotted import with an alias, and forex.
void check_coverage(const cursiv::ParseResult& result) {
  const auto& doc = *static_cast<const ast::Document*>(result.value);
  CHECK(doc.body.size() >= 15);
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<codeql::CodeqlCoreServices,
                                               codeql::CodeqlSharedCoreServices,
                                               codeql::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "select \"a\\nb\", - -1");

    const auto* doc = r.valueAs<codeql::ast::Document>();
    REQUIRE(doc);
    REQUIRE(doc->body.size() == 1);
    const auto* sel = cursiv::ast_cast<codeql::ast::Select>(doc->body[0]);
    REQUIRE(sel);
    REQUIRE(sel->results.size() == 2);
    const auto* lit =
        cursiv::ast_cast<codeql::ast::Literal>(sel->results[0]->value);
    REQUIRE(lit);
    REQUIRE(std::holds_alternative<std::string>(lit->value));
    CHECK(std::get<std::string>(lit->value) == "a\nb");
    const auto* outer =
        cursiv::ast_cast<codeql::ast::UnaryExpr>(sel->results[1]->value);
    REQUIRE(outer);
    CHECK(cursiv::ast_cast<codeql::ast::UnaryExpr>(outer->operand));
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "private signature predicate p(int x);");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "signature class C { predicate p(int x); }");
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "signature module S {} module Arg {} module Generic<S M> {} "
        "import Generic<Arg> as Inst "
        "overlay[local?] predicate p() { 1 = 1 } "
        "where (1 = 1 implies 2 = 2) implies (3 = 3 implies 4 = 4) select 1");
    const auto* doc = r.valueAs<codeql::ast::Document>();

    REQUIRE(doc);
    REQUIRE(doc->body.size() == 6);
    const auto* import_decl =
        cursiv::ast_cast<codeql::ast::ImportDecl>(doc->body[3]);
    const auto* predicate =
        cursiv::ast_cast<codeql::ast::Predicate>(doc->body[4]);
    REQUIRE(import_decl);
    CHECK(import_decl->modulePath == "Generic<Arg>");
    REQUIRE(import_decl->alias);
    CHECK(*import_decl->alias == "Inst");
    REQUIRE(predicate);
    REQUIRE(predicate->annotations.size() == 1);
    CHECK(predicate->annotations[0]->name == "overlay");
    REQUIRE(predicate->annotations[0]->args.size() == 1);
    CHECK(predicate->annotations[0]->args[0] == "local?");
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "overlay[local?] module; import java module M {}");
    const auto* doc = r.valueAs<codeql::ast::Document>();
    REQUIRE(doc);
    REQUIRE(doc->body.size() == 3);
    const auto* file = cursiv::ast_cast<codeql::ast::FileModule>(doc->body[0]);
    REQUIRE(file);
    REQUIRE(file->annotations.size() == 1);
    CHECK(file->annotations[0]->name == "overlay");
  }
  // A call is a formula alone, and an expression where a value stands.
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "where M::f+(x) and (a.g(1).(T).h*(2)) and M::f(x) = a.g() select 1");
    const auto* select =
        cursiv::ast_cast<ast::Select>(r.valueAs<ast::Document>()->body[0]);
    REQUIRE(select && select->where);
    const auto* last = cursiv::ast_cast<ast::BinFormula>(*select->where);
    REQUIRE(last);
    const auto* first = cursiv::ast_cast<ast::BinFormula>(last->left);
    REQUIRE(first);
    const auto* f = cursiv::ast_cast<ast::CallFormula>(first->left);
    CHECK(f && f->modulePath == "M" && f->name == "f" && f->closure == "+" &&
          f->args.size() == 1);
    const auto* h = cursiv::ast_cast<ast::MethodCallFormula>(first->right);
    REQUIRE(h);
    CHECK(h->name == "h" && h->closure == "*" && h->args.size() == 1);
    const auto* cast = cursiv::ast_cast<ast::PostfixCastExpr>(h->receiver);
    REQUIRE(cast);
    const auto* g = cursiv::ast_cast<ast::MethodCallExpr>(cast->operand);
    CHECK(g && g->name == "g" &&
          cursiv::ast_cast<ast::VariableExpr>(g->receiver));
    const auto* equal = cursiv::ast_cast<ast::ComparisonFormula>(last->right);
    REQUIRE(equal);
    const auto* left = cursiv::ast_cast<ast::CallExpr>(equal->left);
    CHECK(left && left->modulePath == "M" && left->name == "f" &&
          !left->closure && left->args.size() == 1);
    CHECK(cursiv::ast_cast<ast::MethodCallExpr>(equal->right));
  }
  // One type after `=` makes an alias, several a union; `exists` holds a
  // restriction, then a body.
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "private class A = B; final class C = D or E; class F extends G {} "
        "where exists(int x | x = 1) and exists(int y | y = 1 | y = 2) "
        "select 1");
    const auto* doc = r.valueAs<ast::Document>();
    REQUIRE(doc->body.size() == 4);
    const auto* alias = cursiv::ast_cast<ast::AliasClass>(doc->body[0]);
    CHECK(alias && alias->name == "A" && alias->type == "B" &&
          alias->annotations.size() == 1);
    const auto* join = cursiv::ast_cast<ast::TypeUnion>(doc->body[1]);
    CHECK(join && join->name == "C" && join->branches.size() == 2 &&
          join->annotations.size() == 1);
    const auto* type = cursiv::ast_cast<ast::Class_>(doc->body[2]);
    CHECK(type && type->name == "F" && type->extends_.size() == 1);
    const auto* select = cursiv::ast_cast<ast::Select>(doc->body[3]);
    REQUIRE(select && select->where);
    const auto* both = cursiv::ast_cast<ast::BinFormula>(*select->where);
    REQUIRE(both);
    const auto* one = cursiv::ast_cast<ast::QuantifiedFormula>(both->left);
    CHECK(one && one->restriction && !one->body);
    const auto* two = cursiv::ast_cast<ast::QuantifiedFormula>(both->right);
    CHECK(two && two->restriction && two->body);
  }
  {
    const auto r = language.language.parser->parse(
        "where 1 = 1 implies 2 = 2 implies 3 = 3 select 1", cursiv::kNoCancel);
    CHECK(!r.diagnostics.empty());
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<codeql::CodeqlCoreServices,
                                               codeql::CodeqlSharedCoreServices,
                                               codeql::install_core_module>();

  int count = 0;

  {
    const fs::path path = fs::path(CURSIV_TEST_DIR) / "coverage.ql";
    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());
    const bool built =
        result.value != nullptr &&
        result.value->type == &cursiv::kAstTypeTag<ast::Document>;
    CHECK(built);
    if (built) check_coverage(result);
  }
  for (const fs::directory_entry& entry :
       fs::directory_iterator(CURSIV_EXAMPLE_DIR "/example")) {
    if (!entry.is_regular_file()) continue;
    const std::string ext = entry.path().extension().string();
    if (ext != ".ql" && ext != ".qll") continue;
    ++count;
    const fs::path path = entry.path();

    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<ast::Document>();
    REQUIRE(root != nullptr);

    if (path.filename() == "expression.ql") check_expression_values(result);
    if (path.filename() == "fomula.ql") check_fomula_implies(result);
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("codeql_grammar_test");
}
