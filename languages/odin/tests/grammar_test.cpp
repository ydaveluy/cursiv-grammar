
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "native_followup.hpp"
#include "odin/CoreServices.hpp"
#include "odin/ast.hpp"
// The smoke test of the language: every corpus document parses clean with no
// diagnostics, one is read back field by field to catch a converter that
// silently mismaps its value, and the coverage document (constructs the
// two-file corpus never reaches) parses clean too.

#include <string>
#include <variant>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

const char* const kExamples[] = {"test.odin", "demo.odin"};

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<odin::OdinCoreServices,
                                               odin::OdinSharedCoreServices,
                                               odin::install_core_module>();
  odin_native_followup(*language.language.parser);
  for (const char* source :
       {"package p\nf :: proc(x: int,) {}\n", "package p\nf: proc(x: int,)\n",
        "package p\nforeign x { f :: proc(x: int,) --- }\n"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source);
  }
  for (const char* source :
       {"// comment only\n", "/* comment only */", "#!x\n", "#+build linux\n",
        "x :: 1\n", "import \"core:fmt\"\n", "package p\nf :: proc(,) {}\n",
        "package p\nf: proc(,)\n",
        "package p\nforeign x { f :: proc(,) --- }\n"}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  for (const char* source : {"", " \t\r\n"}) {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* unit = parsed.valueAs<odin::ast::Unit>();

    REQUIRE(unit);
    CHECK(unit->packageName.empty());
    CHECK(unit->imports.empty());
    CHECK(unit->items.empty());
  }
  for (const char* source : {"package main\n", "package main\nx :: 1\n",
                             "// comment\npackage main\nx :: 1\n",
                             "#+vet !using-stmt\npackage main\nx :: 1\n"}) {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* unit = parsed.valueAs<odin::ast::Unit>();

    REQUIRE(unit);
    CHECK(unit->packageName == "main");
    if (std::string_view(source) == "package main\n") {
      CHECK(unit->items.empty());
    } else {
      const auto* decl =
          unit->items.size() == 1
              ? cursiv::ast_cast<odin::ast::NamedDecl>(unit->items[0])
              : nullptr;
      const auto* number =
          decl ? cursiv::ast_cast<odin::ast::IntLit>(decl->value) : nullptr;
      REQUIRE(decl);
      CHECK(decl->name == "x");
      CHECK(decl->parent == unit);
      REQUIRE(number);
      CHECK(number->text == "1");
      CHECK(number->parent == decl);
    }
  }
  {
    cursiv::test::expectCleanParse(
        *language.language.parser,
        "package p\nS :: struct #simple #packed #align(4) #raw_union "
        "#all_or_none #min_field_align(2) { x: int }\n");
  }
  {
    cursiv::test::expectCleanParse(
        *language.language.parser,
        "package p\nS :: struct #packed #packed { x: int }\n");
  }
  {
    auto doc = language.shared->documentFactory->fromString(
        "package p\nS :: struct #packed #packed { x: int }\n",
        "file:///audit.odin", cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "package p\nS :: struct # packed #packed {x:int}\n"
        "U :: union #no_nil #shared_nil #no_nil {int,string}\n");
    const odin::ast::StructType* structure = nullptr;
    const odin::ast::UnionType* unionType = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* n = cursiv::ast_cast<odin::ast::StructType>(node))
        structure = n;
      if (const auto* n = cursiv::ast_cast<odin::ast::UnionType>(node))
        unionType = n;
    }

    REQUIRE(structure);
    REQUIRE(structure->packed());
    REQUIRE(structure->tags.size() == 2);
    CHECK(structure->tags[0] == "packed");
    CHECK(structure->tags[1] == "packed");
    REQUIRE(unionType);
    REQUIRE(unionType->noNil());
    REQUIRE(unionType->sharedNil());
    REQUIRE(unionType->tags.size() == 3);
    CHECK(unionType->tags[2] == "no_nil");
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<odin::OdinCoreServices,
                                               odin::OdinSharedCoreServices,
                                               odin::install_core_module>();

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<odin::ast::Unit>();
    REQUIRE(root != nullptr);

    const auto& unit = *root;
    CHECK(!unit.items.empty());
  }

  // coverage.odin: a multi-pointer type, a dynamic array's fixed capacity,
  // a three-part slice, #row_major, #reverse, extra struct tags and a
  // `where` clause, an inferred #soa, #load/#defined, and a bare
  // `proc(...)->...` type -- none of which the two-file corpus reaches.
  {
    const std::string text =
        cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/coverage.odin");
    REQUIRE(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<odin::ast::Unit>();
    REQUIRE(root != nullptr);

    const auto& unit = *root;
    const odin::ast::NamedDecl* multiPtr = nullptr;
    const odin::ast::NamedDecl* tight = nullptr;
    for (const odin::ast::Stmt* const item : unit.items) {
      if (item->type != &cursiv::kAstTypeTag<odin::ast::NamedDecl>) continue;
      const auto& decl = *static_cast<const odin::ast::NamedDecl*>(item);
      if (decl.name == "multi_ptr") multiPtr = &decl;
      if (decl.name == "Tight") tight = &decl;
    }
    REQUIRE(multiPtr != nullptr);
    REQUIRE(multiPtr->value != nullptr);
    REQUIRE(multiPtr->value->type == &cursiv::kAstTypeTag<odin::ast::ProcExpr>);
    const auto& proc =
        *static_cast<const odin::ast::ProcExpr*>(multiPtr->value);
    REQUIRE(proc.params.size() == 1);
    REQUIRE(proc.params[0]->type != nullptr);
    REQUIRE(proc.params[0]->type->type ==
            &cursiv::kAstTypeTag<odin::ast::MultiPointerType>);

    REQUIRE(tight != nullptr);
    REQUIRE(tight->typeDecl != nullptr);
    REQUIRE(tight->typeDecl->type ==
            &cursiv::kAstTypeTag<odin::ast::StructType>);
    const auto& tightStruct =
        *static_cast<const odin::ast::StructType*>(tight->typeDecl);
    REQUIRE(tightStruct.simple());
    REQUIRE(tightStruct.allOrNone());
    REQUIRE(!tightStruct.minFieldAlign.empty());
    REQUIRE(tightStruct.whereConditions.size() == 1);
    CHECK(tightStruct.fields.size() == 2);
  }

  // test.odin, read back field by field.
  const std::string testText =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/test.odin");
  const cursiv::ParseResult result =
      language.language.parser->parse(testText, cursiv::kNoCancel);
  const auto& unit = *static_cast<const odin::ast::Unit*>(result.value);
  CHECK(unit.packageName == "main");
  REQUIRE(unit.imports.size() == 1);
  CHECK(unit.imports[0]->path == "\"core:fmt\"");
  REQUIRE(unit.items.size() == 1);

  REQUIRE(unit.items[0]->type == &cursiv::kAstTypeTag<odin::ast::NamedDecl>);
  const auto& mainDecl =
      *static_cast<const odin::ast::NamedDecl*>(unit.items[0]);
  CHECK(mainDecl.name == "main");

  const auto* const root =
      cursiv::ast_cast<odin::ast::ProcExpr>(mainDecl.value);
  REQUIRE(root != nullptr);
  const auto& mainProc = *root;
  REQUIRE(mainProc.body != nullptr);
  REQUIRE(mainProc.body->type == &cursiv::kAstTypeTag<odin::ast::Block>);
  const auto& body = *static_cast<const odin::ast::Block*>(mainProc.body);
  REQUIRE(body.items.size() == 2);
  REQUIRE(body.items[1]->type == &cursiv::kAstTypeTag<odin::ast::VarDecl>);
  const auto& varDecl = *static_cast<const odin::ast::VarDecl*>(body.items[1]);
  REQUIRE(varDecl.names.size() == 2);
  CHECK(varDecl.names[0] == "i");
  CHECK(varDecl.names[1] == "j");
  REQUIRE(varDecl.values.size() == 2);
  REQUIRE(varDecl.values[0]->type == &cursiv::kAstTypeTag<odin::ast::IntLit>);
  CHECK(static_cast<const odin::ast::IntLit*>(varDecl.values[0])->text == "1");

  // Precedence: `x := <expr>` at package scope, read back as one BinaryExpr
  // (or UnaryExpr) tree. Each check keeps its program text alive for as
  // long as the tree built from it is read.
  cursiv::ParseResult expressionResult;
  auto exprValue = [&](const std::string& text) -> const odin::ast::Expr* {
    expressionResult =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto& r = expressionResult;
    if (r.value == nullptr) return nullptr;
    const auto& u = *static_cast<const odin::ast::Unit*>(r.value);
    if (u.items.size() != 1 ||
        u.items[0]->type != &cursiv::kAstTypeTag<odin::ast::VarDecl>)
      return nullptr;
    const auto& v = *static_cast<const odin::ast::VarDecl*>(u.items[0]);
    return v.values.size() == 1 ? v.values[0] : nullptr;
  };
  auto asBinary = [](const odin::ast::Expr* e) -> const odin::ast::BinaryExpr* {
    return e != nullptr &&
                   e->type == &cursiv::kAstTypeTag<odin::ast::BinaryExpr>
               ? static_cast<const odin::ast::BinaryExpr*>(e)
               : nullptr;
  };

  {  // `1 + 2 * 3` -> `1 + (2 * 3)`: `*` binds tighter than `+`.
    const std::string text = "package p\nx := 1 + 2 * 3\n";
    const auto* top = asBinary(exprValue(text));
    const auto* rhs = top != nullptr ? asBinary(top->right) : nullptr;
    REQUIRE(top != nullptr);
    CHECK(top->op == "+");
    REQUIRE(rhs != nullptr);
    CHECK(rhs->op == "*");
  }
  {  // `a || b && c` -> `a || (b && c)`: `&&` binds tighter than `||`.
    const std::string text = "package p\nx := a || b && c\n";
    const auto* top = asBinary(exprValue(text));
    const auto* rhs = top != nullptr ? asBinary(top->right) : nullptr;
    REQUIRE(top != nullptr);
    CHECK(top->op == "||");
    REQUIRE(rhs != nullptr);
    CHECK(rhs->op == "&&");
  }
  {  // `x == y + 1` -> `x == (y + 1)`: `+` binds tighter than `==`.
    const std::string text = "package p\nz := x == y + 1\n";
    const auto* top = asBinary(exprValue(text));
    const auto* rhs = top != nullptr ? asBinary(top->right) : nullptr;
    REQUIRE(top != nullptr);
    CHECK(top->op == "==");
    REQUIRE(rhs != nullptr);
    CHECK(rhs->op == "+");
  }
  {  // `-a * b` -> `(-a) * b`: unary `-` binds tighter than any binary op.
    const std::string text = "package p\nz := -a * b\n";
    const auto* top = asBinary(exprValue(text));
    const bool leftIsUnary =
        top != nullptr && top->left != nullptr &&
        top->left->type == &cursiv::kAstTypeTag<odin::ast::UnaryExpr>;
    REQUIRE(top != nullptr);
    CHECK(top->op == "*");
    CHECK(leftIsUnary);
  }

  {  // `switch v in val` binds `v` and reads its cases as types; with the
     // `in` inside parentheses the switch stays a plain one.
    const std::string text =
        "package p\nmain :: proc() {\n  switch v in val {\n  case int:\n"
        "  case ^Foo, nil:\n  case:\n  }\n  switch (a in b) {\n"
        "  case true:\n  }\n}\n";
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& u = *static_cast<const odin::ast::Unit*>(r.value);
    const auto& decl = *static_cast<const odin::ast::NamedDecl*>(u.items[0]);
    const auto& proc = *static_cast<const odin::ast::ProcExpr*>(decl.value);
    const auto& block = *static_cast<const odin::ast::Block*>(proc.body);
    REQUIRE(block.items.size() == 2);
    REQUIRE(block.items[0]->type ==
            &cursiv::kAstTypeTag<odin::ast::TypeSwitchStmt>);
    REQUIRE(block.items[1]->type ==
            &cursiv::kAstTypeTag<odin::ast::SwitchStmt>);
    const auto& ts =
        *static_cast<const odin::ast::TypeSwitchStmt*>(block.items[0]);
    CHECK(ts.name == "v");
    REQUIRE(cursiv::ast_cast<odin::ast::Ident>(ts.value) != nullptr);
    REQUIRE(ts.cases.size() == 3);
    REQUIRE(ts.cases[0]->values.size() == 1);
    REQUIRE(std::holds_alternative<odin::ast::Type*>(ts.cases[0]->values[0]));
    REQUIRE(ts.cases[1]->values.size() == 2);
    REQUIRE(std::holds_alternative<odin::ast::Type*>(ts.cases[1]->values[0]));
    REQUIRE(std::holds_alternative<odin::ast::Expr*>(ts.cases[1]->values[1]));
    CHECK(ts.cases[2]->values.empty());
    const auto& sw = *static_cast<const odin::ast::SwitchStmt*>(block.items[1]);
    REQUIRE(asBinary(sw.tag) != nullptr);
    CHECK(asBinary(sw.tag)->op == "in");
  }

  {  // `a.b` is a package and its name, any other `.name` a field, even on the
     // next line; after a declaration, `.b = 1` is a statement of its own.
    const std::string text =
        "package p\nmain :: proc() {\n  a.b.c\n  .d\n  x := a()\n  .b\n"
        "  y := a\n  .b = 1\n}\n";
    const cursiv::ParseResult r =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& u = *static_cast<const odin::ast::Unit*>(r.value);
    const auto& decl = *static_cast<const odin::ast::NamedDecl*>(u.items[0]);
    const auto& proc = *static_cast<const odin::ast::ProcExpr*>(decl.value);
    const auto& items = static_cast<const odin::ast::Block*>(proc.body)->items;
    REQUIRE(items.size() == 4);

    const auto* stmt = cursiv::ast_cast<odin::ast::ExprStmt>(items[0]);
    const auto* d =
        stmt ? cursiv::ast_cast<odin::ast::MemberExpr>(stmt->value) : nullptr;
    const auto* c =
        d ? cursiv::ast_cast<odin::ast::MemberExpr>(d->object) : nullptr;
    const auto* ab =
        c ? cursiv::ast_cast<odin::ast::Ident>(c->object) : nullptr;
    REQUIRE(ab);
    CHECK(d->field == "d");
    CHECK(c->field == "c");
    CHECK(ab->pkg == "a");
    CHECK(ab->name == "b");

    const auto* x = cursiv::ast_cast<odin::ast::VarDecl>(items[1]);
    const auto* b =
        x ? cursiv::ast_cast<odin::ast::MemberExpr>(x->values[0]) : nullptr;
    const auto* call =
        b ? cursiv::ast_cast<odin::ast::CallExpr>(b->object) : nullptr;
    const auto* callee =
        call ? cursiv::ast_cast<odin::ast::Ident>(call->callee) : nullptr;
    REQUIRE(callee);
    CHECK(b->field == "b");
    CHECK(callee->pkg.empty());
    CHECK(callee->name == "a");

    const auto* y = cursiv::ast_cast<odin::ast::VarDecl>(items[2]);
    const auto* lone =
        y ? cursiv::ast_cast<odin::ast::Ident>(y->values[0]) : nullptr;
    const auto* assign = cursiv::ast_cast<odin::ast::AssignStmt>(items[3]);
    const auto* target =
        assign ? cursiv::ast_cast<odin::ast::ImplicitSelectorExpr>(
                     assign->targets[0])
               : nullptr;
    REQUIRE(lone);
    CHECK(lone->pkg.empty());
    CHECK(lone->name == "a");
    REQUIRE(target);
    CHECK(target->name == "b");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("odin_grammar_test");
}
