
#include <algorithm>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "rust/CoreServices.hpp"
#include "rust/ast.hpp"
// The smoke test of the language: every file in example/ parses clean and
// builds a Crate.

#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"

namespace {

std::vector<std::string> split(const std::string& s, char sep) {
  std::vector<std::string> parts;
  std::stringstream ss(s);
  std::string item;
  while (std::getline(ss, item, sep))
    if (!item.empty()) parts.push_back(item);
  return parts;
}

const rust::ast::Expr* initializer(const cursiv::ParseResult& result) {
  if (!result.accepted || !result.diagnostics.empty()) return nullptr;
  const auto* root = result.valueAs<rust::ast::Crate>();
  if (!root || root->items.size() != 1) return nullptr;
  const auto* fn = cursiv::ast_cast<rust::ast::Function>(root->items[0]);
  if (!fn || !fn->body || fn->body->statements.size() != 1) return nullptr;
  const auto* stmt =
      cursiv::ast_cast<rust::ast::LetStmt>(fn->body->statements[0]);
  return stmt ? stmt->value : nullptr;
}

void float_dot_guard(const cursiv::Parser& parser) {
  for (const std::string_view name : {"x", "_x", "é", "Ω", "日", "𝒳"}) {
    for (const bool call : {false, true}) {
      const std::string text = "fn main() { let _ = 1." + std::string(name) +
                               (call ? "(); }" : "; }");
      const auto result = parser.parse(text, cursiv::kNoCancel);
      const auto* expr = initializer(result);
      const rust::ast::Expr* receiver = nullptr;
      if (call) {
        const auto* method = cursiv::ast_cast<rust::ast::MethodCallExpr>(expr);
        REQUIRE(method);
        CHECK(method->method == name);
        receiver = method->receiver;
      } else {
        const auto* field = cursiv::ast_cast<rust::ast::FieldExpr>(expr);
        REQUIRE(field);
        CHECK(field->field == name);
        receiver = field->receiver;
      }
      const auto* integer = cursiv::ast_cast<rust::ast::LiteralExpr>(receiver);
      REQUIRE(integer);
      CHECK(integer->text == "1");
    }
  }
  for (const std::string_view literal :
       {"1.", "1.0", "1.0e2", "1e2", "1f32", "1.0f32"}) {
    for (const std::string_view gap : {"", " ", "/* comment */"}) {
      const std::string text = "fn main() { let _ = " + std::string(literal) +
                               std::string(gap) + "; }";
      const auto result = parser.parse(text, cursiv::kNoCancel);
      const auto* value =
          cursiv::ast_cast<rust::ast::LiteralExpr>(initializer(result));
      REQUIRE(value);
      CHECK(value->text == literal);
    }
  }
  for (const bool inclusive : {false, true}) {
    const std::string text = inclusive ? "fn main() { let _ = 1..=2; }"
                                       : "fn main() { let _ = 1..2; }";
    const auto result = parser.parse(text, cursiv::kNoCancel);
    const auto* range =
        cursiv::ast_cast<rust::ast::RangeExpr>(initializer(result));
    REQUIRE(range);
    CHECK(range->inclusive == inclusive);
    const auto* start = cursiv::ast_cast<rust::ast::LiteralExpr>(range->start);
    const auto* end = cursiv::ast_cast<rust::ast::LiteralExpr>(range->end);
    REQUIRE(start);
    REQUIRE(end);
    CHECK(start->text == "1");
    CHECK(end->text == "2");
  }
}

void comparison_chaining(const cursiv::Parser& parser) {
  {
    const std::string text = "fn main() { let _ = a < b < c; }";
    const auto result = parser.parse(text, cursiv::kNoCancel);
    const auto* outer =
        cursiv::ast_cast<rust::ast::BinaryExpr>(initializer(result));
    const auto* inner =
        outer ? cursiv::ast_cast<rust::ast::BinaryExpr>(outer->left) : nullptr;
    REQUIRE(outer);
    REQUIRE(inner);
    CHECK(outer->op == rust::ast::Operator::lt);
    CHECK(inner->op == rust::ast::Operator::lt);
  }
  {
    const std::string text = "fn main() { let _ = (a < b) < c; }";
    const auto result = parser.parse(text, cursiv::kNoCancel);
    const auto* const outer =
        cursiv::ast_cast<rust::ast::BinaryExpr>(initializer(result));
    REQUIRE(outer);
    CHECK(outer->op == rust::ast::Operator::lt);
    const auto* const paren =
        cursiv::ast_cast<rust::ast::GroupedExpr>(outer->left);
    const auto* const inner =
        paren ? cursiv::ast_cast<rust::ast::BinaryExpr>(paren->inner) : nullptr;
    REQUIRE(inner);
    CHECK(inner->op == rust::ast::Operator::lt);
  }
  {
    // Bitwise `&` still binds tighter than a comparison beside it.
    const std::string text = "fn main() { let _ = a & b < c; }";
    const auto result = parser.parse(text, cursiv::kNoCancel);
    const auto* const cmp =
        cursiv::ast_cast<rust::ast::BinaryExpr>(initializer(result));
    REQUIRE(cmp);
    CHECK(cmp->op == rust::ast::Operator::lt);
    const auto* const band = cursiv::ast_cast<rust::ast::BinaryExpr>(cmp->left);
    REQUIRE(band);
    CHECK(band->op == rust::ast::Operator::bit_and);
  }
}

void literal_regressions(const cursiv::Parser& parser) {
  for (const std::string_view comment :
       {"//\n", "//\r\n", "// body\rfn ignored(){}\n"}) {
    const std::string text = std::string(comment) + "fn main(){}";
    const auto result = cursiv::test::expectCleanParse(parser, text);
    const auto* root = result.valueAs<rust::ast::Crate>();
    const auto* function =
        root && root->items.size() == 1
            ? cursiv::ast_cast<rust::ast::Function>(root->items[0])
            : nullptr;

    REQUIRE(function);
    CHECK(function->name == "main");
  }
  for (const std::string_view gap :
       {" ", "/* comment */", "/**/", "/***/", "// comment\n", "\u200e"}) {
    const std::string text =
        "#!" + std::string(gap) + "[allow(unused)] fn main(){}";
    const auto result = cursiv::test::expectCleanParse(parser, text);
    const auto* root = result.valueAs<rust::ast::Crate>();

    REQUIRE(root);
    REQUIRE(root->innerAttrs.size() == 1);
    CHECK(root->items.size() == 1);
  }
  for (const std::string_view comment : {"/** doc */", "/*! doc */"}) {
    const std::string text =
        "#! " + std::string(comment) + " [not Rust]\nfn main(){}";
    const auto result = cursiv::test::expectCleanParse(parser, text);
    const auto* root = result.valueAs<rust::ast::Crate>();

    REQUIRE(root);
    CHECK(root->innerAttrs.empty());
    CHECK(root->items.size() == 1);
  }
  for (const std::string_view literal :
       {"b'a'", R"(b'\xff')", "'é'", "'日'", "'🦀'", R"('\u{1_f9_80}')",
        R"("\u{1_f9_80}")", "\"a\\\r\nb\"", "b\"a\\\r\nb\"", R"(c"hello")",
        R"(c"\xff")", R"(cr#"raw"#)"}) {
    const std::string text =
        "fn main() { let _ = " + std::string(literal) + "; }";
    const auto result = parser.parse(text, cursiv::kNoCancel);
    const auto* value =
        cursiv::ast_cast<rust::ast::LiteralExpr>(initializer(result));
    REQUIRE(value);
    CHECK(value->text == literal);
  }
  for (const std::string_view literal : {"b'é'", "b'\t'", "b\"é\""}) {
    const std::string text =
        "fn main() { let _ = " + std::string(literal) + "; }";
    const auto result = parser.parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const std::string_view space :
       {"\t", "\v", "\f", "\u0085", "\u200e", "\u200f", "\u2028", "\u2029"}) {
    const std::string text = "fn" + std::string(space) + "main(){}";
    cursiv::test::expectCleanParse(parser, text);
  }
  cursiv::test::expectCleanParse(
      parser, "\xEF\xBB\xBF#!/usr/bin/env rustx\nfn main(){}");

  for (const std::string_view literal :
       {"1tag", "1.0tag", R"("text"tag)", R"(r#"raw"#tag)", "b'x'tag",
        R"(b"bytes"tag)", R"(br#"raw"#tag)", R"(c"C"tag)", R"(cr#"raw"#tag)",
        "'é'tag"}) {
    const std::string text = "m!(" + std::string(literal) + ");";
    const auto result = cursiv::test::expectCleanParse(parser, text);
    const auto* root = result.valueAs<rust::ast::Crate>();
    const auto* macro =
        root && root->items.size() == 1
            ? cursiv::ast_cast<rust::ast::MacroStmt>(root->items[0])
            : nullptr;

    REQUIRE(macro);
    REQUIRE(macro->tokens);
    REQUIRE(macro->tokens->children.size() == 1);
    CHECK(macro->tokens->children[0]->token == literal);
  }
}

void modern_statements(const cursiv::Parser& parser) {
  {
    const std::string text = "fn main(){ let _ = async move || 1; }";
    const auto result = parser.parse(text, cursiv::kNoCancel);
    const auto* closure =
        cursiv::ast_cast<rust::ast::ClosureExpr>(initializer(result));
    REQUIRE(closure);
    REQUIRE(closure->isAsync);
    CHECK(closure->isMove);
  }
  // A statement that is a block ends with it.
  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "fn f(){ {g} (a, b); if a {b} else {c} -1 }");
    const auto* root = result.valueAs<rust::ast::Crate>();
    REQUIRE(root && root->items.size() == 1);
    const auto* function =
        cursiv::ast_cast<rust::ast::Function>(root->items[0]);
    REQUIRE(function && function->body);
    const auto& statements = function->body->statements;
    REQUIRE(statements.size() == 3);
    const auto* tuple = cursiv::ast_cast<rust::ast::ExprStmt>(statements[1]);
    REQUIRE(tuple);
    CHECK(cursiv::ast_cast<rust::ast::TupleExpr>(tuple->value));
    CHECK(cursiv::ast_cast<rust::ast::UnaryExpr>(function->body->tailExpr));
  }
  for (const auto source : {"fn f(){ #[cfg(x)] { return a; } &b }",
                            "fn f(){ if a { return; } |x| x + 1 }"}) {
    const auto result = cursiv::test::expectCleanParse(parser, source, source);
    const auto* root = result.valueAs<rust::ast::Crate>();
    REQUIRE(root && root->items.size() == 1);
    const auto* function =
        cursiv::ast_cast<rust::ast::Function>(root->items[0]);
    REQUIRE(function && function->body);
    CHECK(function->body->statements.size() == 1);
    CHECK(function->body->tailExpr);
  }
  // Attributes cover the calls behind their block.
  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "fn f(){ let x = #[inline] #[cold] {b}.c(); }");
    const auto* attributed =
        cursiv::ast_cast<rust::ast::AttrExpr>(initializer(result));
    REQUIRE(attributed && attributed->attrs.size() == 2);
    CHECK(cursiv::ast_cast<rust::ast::MethodCallExpr>(attributed->value));
  }
  // The `+` after a function's result adds a bound to the function.
  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "fn f(g: impl Fn(u8) -> u8 + Send){}");
    const auto* root = result.valueAs<rust::ast::Crate>();
    REQUIRE(root && root->items.size() == 1);
    const auto* function =
        cursiv::ast_cast<rust::ast::Function>(root->items[0]);
    REQUIRE(function && function->params.size() == 1);
    const auto* type =
        cursiv::ast_cast<rust::ast::ImplTraitTy>(function->params[0]->type);
    REQUIRE(type);
    CHECK(type->bounds.size() == 2);
  }
  const std::string text =
      "struct S<const N: usize = 4>; "
      "fn main(){ let Some(x) = Some(1) else { return; }; }";
  const auto result = cursiv::test::expectCleanParse(parser, text);
  const auto* root = result.valueAs<rust::ast::Crate>();
  REQUIRE(root);

  REQUIRE(root->items.size() == 2);
  const auto* structure = cursiv::ast_cast<rust::ast::Struct>(root->items[0]);
  const auto* parameter = structure && structure->generics &&
                                  structure->generics->params.size() == 1
                              ? cursiv::ast_cast<rust::ast::ConstParam>(
                                    structure->generics->params[0])
                              : nullptr;
  const auto* value =
      parameter
          ? cursiv::ast_cast<rust::ast::LiteralExpr>(parameter->defaultValue)
          : nullptr;
  const auto* function = cursiv::ast_cast<rust::ast::Function>(root->items[1]);
  const auto* statement =
      function && function->body && function->body->statements.size() == 1
          ? cursiv::ast_cast<rust::ast::LetStmt>(function->body->statements[0])
          : nullptr;
  REQUIRE(value);
  CHECK(value->text == "4");
  REQUIRE(statement);
  REQUIRE(statement->value);
  REQUIRE(statement->elseBranch);
  CHECK(statement->elseBranch->statements.size() == 1);
}

void comparison_validation(rust::RustCoreServices& language) {
  for (const bool parenthesized : {false, true}) {
    const std::string text = parenthesized ? "fn main(){ let _ = (a < b) < c; }"
                                           : "fn main(){ let _ = a < b < c; }";
    const auto document = language.shared.documentFactory->fromString(
        text, "file:///comparison.rs", cursiv::kNoCancel);
    REQUIRE(document->parseResult.accepted);
    REQUIRE(!document->parseResult.cst().recovered());
    CHECK(document->parseResult.diagnostics.empty());
    const auto diagnostics = language.documentValidator->validateDocument(
        *document, cursiv::kNoCancel);
    REQUIRE(diagnostics.size() == (parenthesized ? 0u : 1u));
    if (!parenthesized) {
      CHECK(diagnostics[0].message.find("cannot be chained") !=
            std::string::npos);
      CHECK(diagnostics[0].range.begin == text.rfind('<'));
      CHECK(diagnostics[0].range.end == text.rfind('<') + 1);
    }
  }
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<rust::RustCoreServices,
                                               rust::RustSharedCoreServices,
                                               rust::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "macro_rules! m { () => { 1 } }");

    const auto* crate = r.valueAs<rust::ast::Crate>();
    REQUIRE(crate);
    REQUIRE(!crate->items.empty());
    const auto* m = cursiv::ast_cast<rust::ast::MacroRulesDef>(crate->items[0]);
    REQUIRE(m);
    REQUIRE(m->tokens);
    CHECK(m->tokens->open == "{");
    REQUIRE(m->tokens->children.size() == 3);
    CHECK(m->tokens->children[0]->open == "(");
    CHECK(m->tokens->children[2]->open == "{");
    REQUIRE(m->tokens->children[2]->children.size() == 1);
    CHECK(m->tokens->children[2]->children[0]->token == "1");
  }
}

void native_identifiers_and_operators(const cursiv::Parser& parser) {
  for (const auto text :
       {"fn fn(){}", "fn gen(){}", "fn r#self(){}", "m!(r#crate);", "m!(r#_);",
        "m!()", "m![]", "use;", "use ::;", "use {,};",
        "fn f(){loop{continue 1;}}", "fn f(){match x {1=>2 2=>3}}",
        "fn f(x:u8){let _=match x{4..=>1};}", "fn f(){let _ = a < < b;}",
        "fn f(){let _ = a > /*gap*/ > b;}", "fn f(self:::A){}",
        "fn f(mut self:::A){}", "fn f(a:u8,self){}", "fn f(a:u8,&self){}",
        "fn f(a:u8,self: Self){}", "fn f(a:u8,mut self: Self){}",
        "fn f(a:u8,#[attr] self){}", "fn f(){m!() x}"}) {
    const auto result = parser.parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const bool mutable_ : {false, true}) {
    const std::string text = mutable_ ? "fn f(){let _ = &raw mut value;}"
                                      : "fn f(){let _ = &raw const value;}";
    const auto result = parser.parse(text, cursiv::kNoCancel);
    const auto* borrow =
        cursiv::ast_cast<rust::ast::BorrowExpr>(initializer(result));
    REQUIRE(borrow);
    REQUIRE(borrow->isRaw);
    CHECK(borrow->isMut == mutable_);
    CHECK(!borrow->doubleAmp);
  }

  for (const auto source :
       {"fn f(#[attr] &mut self, a:u8){}", "fn f(a:u8,self::A(x):T){}",
        "trait A { fn legacy(i32); }", "fn f(){match x {1=>{}, 2=>{}}}",
        "fn f(){match x {1=>{} 2=>3}}", "fn f(){match x {1=>2, 2=>3}}"}) {
    cursiv::test::expectCleanParse(parser, source, source);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        parser, "fn f(){let _ = &&raw const value;}");
    const auto* borrow =
        cursiv::ast_cast<rust::ast::BorrowExpr>(initializer(result));

    REQUIRE(borrow);
    REQUIRE(borrow->doubleAmp);
    REQUIRE(borrow->isRaw);
    CHECK(!borrow->isMut);
  }
  {
    const auto result = parser.parse("use ::*; use *;", cursiv::kNoCancel);
    const auto* crate = result.valueAs<rust::ast::Crate>();
    const auto* absolute =
        crate && crate->items.size() == 2
            ? cursiv::ast_cast<rust::ast::UseDecl>(crate->items[0])
            : nullptr;
    const auto* relative =
        crate && crate->items.size() == 2
            ? cursiv::ast_cast<rust::ast::UseDecl>(crate->items[1])
            : nullptr;
    REQUIRE(absolute);
    REQUIRE(relative);
    REQUIRE(absolute->tree);
    REQUIRE(relative->tree);
    REQUIRE(absolute->tree->leadingSep);
    REQUIRE(!relative->tree->leadingSep);
    REQUIRE(absolute->tree->isGlob);
    CHECK(relative->tree->isGlob);
  }

  {
    const auto result = parser.parse(
        "fn f(){let _ = construct::<T,{ N },1,-2>();}", cursiv::kNoCancel);
    const auto* call =
        cursiv::ast_cast<rust::ast::CallExpr>(initializer(result));
    const auto* callee =
        call ? cursiv::ast_cast<rust::ast::PathExpr>(call->callee) : nullptr;
    const auto* arguments =
        callee && callee->path && callee->path->segments.size() == 1
            ? callee->path->segments[0]->args
            : nullptr;
    REQUIRE(call);
    REQUIRE(arguments);
    REQUIRE(arguments->args.size() == 4);
    REQUIRE(cursiv::ast_cast<rust::ast::TypeArg>(arguments->args[0]));
    REQUIRE(cursiv::ast_cast<rust::ast::PathTy>(
        cursiv::ast_cast<rust::ast::TypeArg>(arguments->args[0])->type));
    REQUIRE(cursiv::ast_cast<rust::ast::ConstArg>(arguments->args[1]));
    REQUIRE(cursiv::ast_cast<rust::ast::ConstArg>(arguments->args[2]));
    CHECK(cursiv::ast_cast<rust::ast::ConstArg>(arguments->args[3]));
  }

  {
    const auto result =
        parser.parse("type F = fn(first: u8, u16, _: u32);", cursiv::kNoCancel);
    const auto* root = result.valueAs<rust::ast::Crate>();
    const auto* alias =
        root && root->items.size() == 1
            ? cursiv::ast_cast<rust::ast::TypeAlias>(root->items[0])
            : nullptr;
    const auto* function =
        alias ? cursiv::ast_cast<rust::ast::BareFnTy>(alias->type) : nullptr;
    REQUIRE(function);
    REQUIRE(function->params.size() == 3);
    REQUIRE(function->params[0]->name);
    CHECK(*function->params[0]->name == "first");
    REQUIRE(!function->params[1]->name);
    REQUIRE(function->params[2]->name);
    CHECK(*function->params[2]->name == "_");
    REQUIRE(cursiv::ast_cast<rust::ast::PathTy>(function->params[0]->type));
    REQUIRE(cursiv::ast_cast<rust::ast::PathTy>(function->params[1]->type));
    CHECK(cursiv::ast_cast<rust::ast::PathTy>(function->params[2]->type));
  }

  {
    const auto result = parser.parse(
        "fn f(x:u8){let name=match x {0..4 => 1, ..0 => 2, 4.. => 3};}",
        cursiv::kNoCancel);
    const auto* root = result.valueAs<rust::ast::Crate>();
    const auto* function =
        root && root->items.size() == 1
            ? cursiv::ast_cast<rust::ast::Function>(root->items[0])
            : nullptr;
    const auto* statement =
        function && function->body && function->body->statements.size() == 1
            ? cursiv::ast_cast<rust::ast::LetStmt>(
                  function->body->statements[0])
            : nullptr;
    const auto* pattern =
        statement ? cursiv::ast_cast<rust::ast::IdentPat>(statement->pattern)
                  : nullptr;
    const auto* match =
        statement ? cursiv::ast_cast<rust::ast::MatchExpr>(statement->value)
                  : nullptr;
    const auto* bounded =
        match && match->arms.size() == 3
            ? cursiv::ast_cast<rust::ast::RangePat>(match->arms[0]->pattern)
            : nullptr;
    const auto* to =
        match && match->arms.size() == 3
            ? cursiv::ast_cast<rust::ast::RangePat>(match->arms[1]->pattern)
            : nullptr;
    const auto* from =
        match && match->arms.size() == 3
            ? cursiv::ast_cast<rust::ast::RangePat>(match->arms[2]->pattern)
            : nullptr;
    REQUIRE(pattern);
    CHECK(pattern->name == "name");
    REQUIRE(bounded);
    REQUIRE(!bounded->inclusive);
    REQUIRE(bounded->start);
    REQUIRE(bounded->end);
    CHECK(bounded->start->text == "0");
    CHECK(bounded->end->text == "4");
    REQUIRE(to);
    REQUIRE(!to->start);
    REQUIRE(to->end);
    CHECK(to->end->text == "0");
    REQUIRE(from);
    REQUIRE(from->start);
    REQUIRE(!from->end);
    CHECK(from->start->text == "4");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        parser,
        "fn foo() where for<> for<> T:T{} type T=for<'a> Trait<'a>; type "
        "U=?Trait;");
    const auto* root = result.valueAs<rust::ast::Crate>();
    const auto* f = root && root->items.size() == 3
                        ? cursiv::ast_cast<rust::ast::Function>(root->items[0])
                        : nullptr;
    const auto* bound = f && f->whereClause && f->whereClause->items.size() == 1
                            ? cursiv::ast_cast<rust::ast::TypeBoundWhereItem>(
                                  f->whereClause->items[0])
                            : nullptr;
    const auto* ty =
        bound ? cursiv::ast_cast<rust::ast::TraitObjectTy>(bound->type)
              : nullptr;

    REQUIRE(bound);
    REQUIRE(bound->forLifetimes);
    REQUIRE(ty);
    REQUIRE(ty->bounds.size() == 1);
    CHECK(!ty->isDyn);
  }
  // Only the first parameter is a receiver, `x.f(1)` calls a method, and a
  // macro call is a statement where nothing goes on with it.
  {
    const auto result = cursiv::test::expectCleanParse(
        parser,
        "fn f(&'a mut self, self::A(x): T) { x.f(1).g.await(2); m!(1); "
        "m!(2).h; m!{ 3 } m![4] } fn g(mut self: ::B, b: C) {}");
    const auto* root = result.valueAs<rust::ast::Crate>();
    const auto* function =
        root && root->items.size() == 2
            ? cursiv::ast_cast<rust::ast::Function>(root->items[0])
            : nullptr;
    REQUIRE(function);
    REQUIRE(function->params.size() == 2);
    CHECK(function->params[0]->isSelf);
    CHECK(function->params[0]->selfByRef);
    CHECK(function->params[0]->isMut);
    CHECK(function->params[0]->selfLifetime == "'a");
    CHECK(!function->params[1]->isSelf);
    CHECK(cursiv::ast_cast<rust::ast::TupleStructPat>(
        function->params[1]->pattern));

    const auto& statements = function->body->statements;
    REQUIRE(statements.size() == 4);
    const auto* calls = cursiv::ast_cast<rust::ast::ExprStmt>(statements[0]);
    REQUIRE(calls);
    const auto* call = cursiv::ast_cast<rust::ast::CallExpr>(calls->value);
    REQUIRE(call);
    const auto* await = cursiv::ast_cast<rust::ast::AwaitExpr>(call->callee);
    REQUIRE(await);
    const auto* field = cursiv::ast_cast<rust::ast::FieldExpr>(await->receiver);
    REQUIRE(field);
    CHECK(field->field == "g");
    const auto* method =
        cursiv::ast_cast<rust::ast::MethodCallExpr>(field->receiver);
    REQUIRE(method);
    CHECK(method->method == "f");
    CHECK(method->args.size() == 1);

    CHECK(cursiv::ast_cast<rust::ast::MacroStmt>(statements[1]));
    const auto* step = cursiv::ast_cast<rust::ast::ExprStmt>(statements[2]);
    REQUIRE(step);
    const auto* member = cursiv::ast_cast<rust::ast::FieldExpr>(step->value);
    REQUIRE(member);
    CHECK(cursiv::ast_cast<rust::ast::MacroExpr>(member->receiver));
    CHECK(cursiv::ast_cast<rust::ast::MacroStmt>(statements[3]));
    const auto* tail =
        cursiv::ast_cast<rust::ast::MacroExpr>(function->body->tailExpr);
    REQUIRE(tail);
    CHECK(tail->path->segments.size() == 1);
    CHECK(tail->tokens->open == "[");

    const auto* typed = cursiv::ast_cast<rust::ast::Function>(root->items[1]);
    REQUIRE(typed);
    REQUIRE(typed->params.size() == 2);
    CHECK(typed->params[0]->isSelf);
    CHECK(typed->params[0]->isMut);
    CHECK(cursiv::ast_cast<rust::ast::PathTy>(typed->params[0]->selfType));
    CHECK(!typed->params[1]->isSelf);
  }
  const std::string text = "fn f(){let _ = a << b >> c;}";
  const auto result = parser.parse(text, cursiv::kNoCancel);
  const auto* shift =
      cursiv::ast_cast<rust::ast::BinaryExpr>(initializer(result));
  const auto* left =
      shift ? cursiv::ast_cast<rust::ast::BinaryExpr>(shift->left) : nullptr;
  REQUIRE(shift);
  CHECK(shift->op == rust::ast::Operator::shr);
  REQUIRE(left);
  CHECK(left->op == rust::ast::Operator::shl);
  for (const auto source :
       {"fn r#gen(){}", "fn union(){}", "fn f(){let _ = V::<V<u8> >();}",
        "m!();", "m!{}"}) {
    cursiv::test::expectCleanParse(parser, source, source);
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<rust::RustCoreServices,
                                               rust::RustSharedCoreServices,
                                               rust::install_core_module>();

  native_identifiers_and_operators(*language.language.parser);
  float_dot_guard(*language.language.parser);
  comparison_chaining(*language.language.parser);
  literal_regressions(*language.language.parser);
  modern_statements(*language.language.parser);
  comparison_validation(language.language);
  for (const auto* source : {"fn f(u8) {}", "extern \"C\" { fn f(u8); }",
                             "impl C {fn f(&self, u8) {}}"}) {
    const auto checked =
        cursiv::test::validationHelper(language.language, source);
    REQUIRE(checked.diagnostics.size() == 1);
    CHECK(checked.diagnostics.front().code == "rust.anonymous-parameter");
  }
  for (const auto* source :
       {"trait C {fn f(&self, u8);}", "fn f(_: u8, arg: fn(u8)) {}",
        "extern \"C\" { fn f(x: u8, ...); }"}) {
    const auto checked =
        cursiv::test::validationHelper(language.language, source);
    CHECK(checked.diagnostics.empty());
  }

  for (const std::string& path : split(CURSIV_SAMPLES, ',')) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<rust::ast::Crate>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("rust_grammar_test");
}
