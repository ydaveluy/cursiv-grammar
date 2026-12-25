#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "heredoc_cases.hpp"
#include "lpc/CoreServices.hpp"
#include "lpc/ast.hpp"

namespace {

namespace ast = lpc::ast;

const char* const kCleanExamples[] = {
    CURSIV_EXAMPLE_DIR "/example1.lpc", CURSIV_EXAMPLE_DIR "/example2.lpc",
    CURSIV_EXAMPLE_DIR "/lantern.lpc",  CURSIV_TEST_DIR "/expressions.lpc",
    CURSIV_TEST_DIR "/statements.lpc",  CURSIV_TEST_DIR "/declarations.lpc",
};

template <class T>
const T* as(const ast::Expr* e) {
  if (e == nullptr || e->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(e);
}

const ast::FuncDecl* findFunc(const ast::Program& program,
                              std::string_view name) {
  for (const ast::Item* const item : program.items) {
    if (item->type != &cursiv::kAstTypeTag<ast::FuncDecl>) continue;
    const auto* const fn = static_cast<const ast::FuncDecl*>(item);
    if (fn->name == name) return fn;
  }
  return nullptr;
}

const ast::VarDecl* findVarDecl(const ast::CompoundStmt& body,
                                std::string_view name) {
  for (const ast::Item* const item : body.items) {
    if (item->type != &cursiv::kAstTypeTag<ast::VarDecl>) continue;
    const auto* const decl = static_cast<const ast::VarDecl*>(item);
    for (const ast::VarName* const v : decl->names)
      if (v->name == name) return decl;
  }
  return nullptr;
}

const ast::VarName* declaredName(const ast::VarDecl& decl,
                                 std::string_view name) {
  for (const ast::VarName* const v : decl.names)
    if (v->name == name) return v;
  return nullptr;
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<lpc::LpcCoreServices, lpc::LpcSharedCoreServices,
                               lpc::install_core_module>();
    lpc_heredoc_cases::run(audit_language.language);
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "void f(int x) { switch(x) { case x=1: break; case 1+2: break; } }");

    bool assignment = false, arithmetic = false;
    for (const auto* node : audit_result.nodes())
      if (const auto* label = cursiv::ast_cast<lpc::ast::CaseStmt>(node)) {
        assignment =
            assignment || cursiv::ast_cast<lpc::ast::AssignExpr>(label->low);
        arithmetic =
            arithmetic || cursiv::ast_cast<lpc::ast::BinaryExpr>(label->low);
      }
    REQUIRE(assignment);
    REQUIRE(arithmetic);
    const auto checked = cursiv::test::validationHelper(
        audit_language.language,
        "void f(int x) { switch(x) { case x=1: break; } }");
    CHECK(checked.diagnostics.size() == 1);
  }

  const auto language =
      cursiv::createLanguage<lpc::LpcCoreServices, lpc::LpcSharedCoreServices,
                             lpc::install_core_module>();

  for (const auto source :
       {"float f(){return 1_000.5e-2;}", "float f(){return 1._2;}",
        R"LPC(string f(){return "\q";})LPC", "int f(){return '\\x';}",
        "int f(int x : (: 1 :)){return x;}",
        "mixed f(){return (: efun::write, 1 :);}",
        "mixed f(){return calls[0](1);}",
        "int f(){switch(1){case 1..:break;case ..0:break;}return 1;}"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, R"LPC(
async promise<int> f(promise<int> input) {
  int array xs = ({1,2});
  mixed value = map?.item ?? 5;
  value ??= 6;
  mixed key = map?.[0];
  mixed other = map.?[1];
  string text = `value=${value}` "!";
  mixed caught = acatch { await input; };
  mixed slice = xs[<1..<2];
  for(int i=0;i<1;i++){}
  return await input;
}
)LPC");
    bool promise = false, array = false, optionalMember = false,
         optionalIndex = false;
    bool coalesce = false, interpolation = false, concat = false,
         reverse = false, initialization = false;
    for (const auto* n : r.nodes()) {
      if (const auto* t = cursiv::ast_cast<ast::TypeSpec>(n)) {
        promise |= t->baseType == "promise" && t->typeArgument;
        array |= t->arrayKeyword;
      }
      if (const auto* v = cursiv::ast_cast<ast::MemberExpr>(n))
        optionalMember |= v->optional;
      if (const auto* v = cursiv::ast_cast<ast::IndexExpr>(n))
        optionalIndex |= v->optional;
      if (const auto* v = cursiv::ast_cast<ast::BinaryExpr>(n))
        coalesce |= v->op == "??";
      if (const auto* v = cursiv::ast_cast<ast::TemplatePart>(n))
        interpolation |= v->expression != nullptr;
      concat |= cursiv::ast_cast<ast::StringConcat>(n) != nullptr;
      if (const auto* v = cursiv::ast_cast<ast::SliceExpr>(n))
        reverse |= v->lowFromEnd && v->highFromEnd && v->exclusive;
      if (const auto* v = cursiv::ast_cast<ast::ForStmt>(n))
        initialization |= v->initVar && v->initVarOp == "=";
    }

    REQUIRE(promise);
    REQUIRE(array);
    REQUIRE(optionalMember);
    REQUIRE(optionalIndex);
    REQUIRE(coalesce);
    REQUIRE(interpolation);
    REQUIRE(concat);
    REQUIRE(reverse);
    CHECK(initialization);
  }
  for (const auto source : {"int if;", "mixed f(){return (:);}", "int asm;",
                            "int f(){return '\\8';}", "int f(){return '\\9';}",
                            "int f(){return '';}", "int f(){return '\\u0041';}",
                            "int f(){int return;}", "int f(){return map?.;}",
                            "int f(){return `unterminated;}"}) {
    const auto r = language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  for (const auto source :
       {"int f(){return await p;}", "mixed f(){return acatch(1);}",
        "async mixed f(){return catch(await p);}",
        "async mixed f(){return time_expression(acatch(1));}"}) {
    const auto r = cursiv::test::validationHelper(language.language, source);
    CHECK(!r.diagnostics.empty());
  }
  for (const char* const path : kCleanExamples) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<ast::Program>();
    CHECK(root != nullptr);
  }

  // Precedence: `-a * b` must bind the unary minus tighter than `*`, and
  // `a || b && c` must bind `&&` tighter than `||` -- proof the
  // tree shape is right, not just that the file parses.
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/expressions.lpc");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& program = *result.valueAs<ast::Program>();

    const ast::FuncDecl* const fn = findFunc(program, "precedence_test");
    REQUIRE(fn != nullptr);
    REQUIRE(fn->body != nullptr);

    const ast::VarDecl* const r2Decl = findVarDecl(*fn->body, "r2");
    REQUIRE(r2Decl != nullptr);
    const ast::VarName* const r2 = declaredName(*r2Decl, "r2");
    REQUIRE(r2 != nullptr);
    REQUIRE(r2->init != nullptr);
    const auto* const r2Mul = as<ast::BinaryExpr>(r2->init);
    REQUIRE(r2Mul != nullptr);
    CHECK(r2Mul->op == "*");
    const auto* const r2Neg = as<ast::PrefixExpr>(r2Mul->left);
    REQUIRE(r2Neg != nullptr);
    CHECK(r2Neg->op == "-");

    const ast::VarDecl* const r3Decl = findVarDecl(*fn->body, "r3");
    REQUIRE(r3Decl != nullptr);
    const ast::VarName* const r3 = declaredName(*r3Decl, "r3");
    REQUIRE(r3 != nullptr);
    REQUIRE(r3->init != nullptr);
    const auto* const r3Or = as<ast::BinaryExpr>(r3->init);
    REQUIRE(r3Or != nullptr);
    CHECK(r3Or->op == "||");
    const auto* const r3And = as<ast::BinaryExpr>(r3Or->right);
    REQUIRE(r3And != nullptr);
    CHECK(r3And->op == "&&");
  }

  // A `class` type names its class by any identifier, and
  // `new(class Point, ...)` is the construct that exercises it.
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/declarations.lpc");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& program = *result.valueAs<ast::Program>();

    const ast::FuncDecl* const fn = findFunc(program, "use_class");
    REQUIRE(fn != nullptr);
    REQUIRE(fn->body != nullptr);
    const ast::VarDecl* const pDecl = findVarDecl(*fn->body, "p");
    REQUIRE(pDecl != nullptr);
    REQUIRE(pDecl->type != nullptr);
    CHECK(pDecl->type->className == "Point");
    const ast::VarName* const p = declaredName(*pDecl, "p");
    REQUIRE(p != nullptr);
    REQUIRE(p->init != nullptr);
    const auto* const newExpr = as<ast::NewClassExpr>(p->init);
    REQUIRE(newExpr != nullptr);
    CHECK(newExpr->className == "Point");
    REQUIRE(newExpr->inits.size() == 2);
    CHECK(newExpr->inits[0]->name == "x");
    CHECK(newExpr->inits[1]->name == "y");
  }

  // Neighbouring strings, quoted or `@TAG` blocks, are pieces of one string
  // that ends at a template or an operator.
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "string s = @\"a\" \"b\"@T\nc\nT /**/\"d\" `t` @T\ne\nT\"f\" + \"g\";");
    const auto& program = *result.valueAs<ast::Program>();
    REQUIRE(program.items.size() == 1);
    const auto* const decl = cursiv::ast_cast<ast::VarDecl>(program.items[0]);
    REQUIRE(decl != nullptr && decl->names.size() == 1);
    const auto* const sum = as<ast::BinaryExpr>(decl->names[0]->init);
    REQUIRE(sum != nullptr);
    const auto* const outer = as<ast::StringConcat>(sum->left);
    REQUIRE(outer != nullptr);
    const auto* const inner = as<ast::StringConcat>(outer->left);
    REQUIRE(inner != nullptr);
    CHECK(as<ast::TemplateString>(inner->right) != nullptr);

    using Pieces = std::vector<std::string_view>;
    const auto pieces = [](const ast::Expr* e) {
      const auto* const string = as<ast::StringLit>(e);
      return string ? Pieces(string->pieces.begin(), string->pieces.end())
                    : Pieces{};
    };
    CHECK(pieces(inner->left) ==
          Pieces{"@\"a\"", "\"b\"", "@T\nc\nT", "\"d\""});
    CHECK(pieces(outer->right) == Pieces{"@T\ne\nT", "\"f\""});
    CHECK(pieces(sum->right) == Pieces{"\"g\""});
  }

  // A switch range label (`case 1..5:`) carries both bounds.
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/statements.lpc");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& program = *result.valueAs<ast::Program>();

    const ast::FuncDecl* const fn = findFunc(program, "switch_ranges");
    REQUIRE(fn != nullptr);
    REQUIRE(fn->body != nullptr);
    const ast::SwitchStmt* sw = nullptr;
    for (const ast::Item* const item : fn->body->items)
      if (item->type == &cursiv::kAstTypeTag<ast::SwitchStmt>)
        sw = static_cast<const ast::SwitchStmt*>(item);
    REQUIRE(sw != nullptr);
    const ast::CaseStmt* rangeCase = nullptr;
    for (const ast::Stmt* const item : sw->items)
      if (item->type == &cursiv::kAstTypeTag<ast::CaseStmt>) {
        const auto* const c = static_cast<const ast::CaseStmt*>(item);
        if (c->high != nullptr) rangeCase = c;
      }
    REQUIRE(rangeCase != nullptr);
    CHECK(rangeCase->low != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("lpc_grammar_test");
}
