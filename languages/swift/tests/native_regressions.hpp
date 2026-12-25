#pragma once
#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "swift/CoreServices.hpp"
#include "swift/ast.hpp"
namespace native_regressions {
template <class T>
const T* as(const cursiv::AstNode* n) {
  return cursiv::ast_cast<T>(n);
}
inline void run(const swift::SwiftCoreServices& services) {
  namespace ast = swift::ast;
  const auto& parser = *services.parser;
  struct Case {
    const char* name;
    const char* text;
  };
  const Case cases[] = {
      {"array-three-strings", "let x = [\"a\", \"b\", \"c\"]\n"},
      {"array-inner-outer-spaces",
       "let x = [ \" a \" , \"  b  \" , \" c \" ]\n"},
      {"tuple-binding", "let (x, y): (Int, String) = (1, \"a\")\n"},
      {"hashbang", "#!/usr/bin/swift\nlet value = 1\n"},
      {"bom-hashbang", "﻿#!/usr/bin/swift\nlet value = 1\n"},
      {"protocol-effects",
       "public protocol P { init() async throws(MyError)\nfunc f() async\nvar "
       "value: Int { get async throws } }\n"},
      {"bom", "﻿let value = 1\n"},
      {"string-comment-text", "let s = \"/* literal */ // literal\"\n"},
      {"basics", "let x = 1 + 2 * 3\nlet y: Int? = nil\n"},
      {"qualified-type", "var value: Module.Outer<Int>.Inner<String>\n"},
      {"qualified-expression", "let x = Module.Value.member\n"},
      {"metatype", "let t: Module.Value.Type = Module.Value.self\n"},
      {"async-function",
       "func f() async throws -> Int { return try await g() }\n"},
      {"async-type", "typealias F = (Int) async throws -> String\n"},
      {"async-closure",
       "let f = { (x: Int) async throws -> Int in return try await g(x) }\n"},
      {"actor",
       "public actor Counter { var value = 0\nnonisolated func ping() async {} "
       "}\n"},
      {"any-type", "func f(_ x: any P & Q) -> any R {}\n"},
      {"some-type", "func f() -> some P & Q {}\n"},
      {"shorthand-if", "func f(_ x: Int?) { if let x { print(x) } }\n"},
      {"shorthand-guard",
       "func f(_ x: Int?) { guard let x else { return }; print(x) }\n"},
      {"unavailable", "if #unavailable(macOS 13.0) { print(1) }\n"},
      {"availability-patch", "if #available(macOS 13.1.2, *) { print(1) }\n"},
      {"for-await",
       "func f() async throws { for try await value in values { print(value) } "
       "}\n"},
      {"typed-throws", "func f() throws(MyError) -> Int { throw error }\n"},
      {"typed-throws-type", "typealias F = () throws(MyError) -> Int\n"},
      {"accessor-effects",
       "struct S { var x: Int { get async throws { return try await g() } } "
       "}\n"},
      {"prefix-chain", "let x = !!value\nlet y = -~value\n"},
      {"inout-prefix", "f(&value)\n"},
      {"escaped-name", "let `class` = 1\nprint(`class`)\n"},
      {"unicode-name", "let café = 42\nlet 日本語 = café\n"},
      {"negative-literals", "let a = -42\nlet b = -1.25\n"},
      {"raw-interpolation", "let x = #\"a\\#(value)b\"#\n"},
      {"multiple-interpolation", "let x = \"a\\(x, radix: 16)b\"\n"},
      {"if-expression", "let x = if flag { 1 } else { 2 }\n"},
      {"switch-expression",
       "let x = switch value { case 1: 10\ndefault: 20 }\n"},
      {"pack", "func f<each T>(_ x: repeat each T) {}\n"},
      {"ownership",
       "func f(_ x: borrowing Value, _ y: consuming Value) { let a = copy "
       "x\nlet b = consume y }\n"},
      {"raw-regex", "let regex = #/[a-z]+/#\n"},
      {"bare-regex", "let regex = /[a-z]+/\n"},
      {"protocol-init",
       "protocol P { init()\nfunc f()\nvar value: Int { get } }\n"},
      {"function-attrs",
       "@MainActor public func f(_ x: @Sendable () async -> Void) async {}\n"},
      {"parameter-type-attrs",
       "func f(_ x: @escaping @Sendable () -> Void) {}\n"},
      {"generic-trailing-comma", "func f<T,>(_ x: T,) {}\n"},
      {"keypath", "let x = \\Module.Person.name\n"},
      {"dollar-in-name", "let foo$bar = 1\nprint(foo$bar)\n"},
      {"escaped-punctuation", "let `a-b` = 1\nprint(`a-b`)\n"},
      {"escaped-spaces", "let `a b` = 1\nprint(`a b`)\n"},
      {"string-spaces", "let s = \"  \\(value)   \"\n"},
      {"string-multispace-continuation", "let s = \"\"\"\na\\   \nb\n\"\"\"\n"},
      {"self-postfix", "self.foo(x: 1)\nsuper.value[index: 2]\nself.init()\n"},
      {"implicit-postfix", "let x = .foo.bar(1)\n"},
      {"division", "let x = a / b / c\n"},
      {"contextual-functions", "copy(x)\nconsume(y)\nactor()\n"},
  };
  for (const auto& c : cases) {
    const std::string text = c.text;
    const auto result = cursiv::test::expectCleanParse(parser, text);
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value != nullptr;
    const auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        parents = false;
        return;
      }
      services.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &n;
            self(self, child);
          });
    };
    if (result.value) walk(walk, *result.value);
    parents &= seen.size() == result.nodes().size();
    const auto validation = cursiv::test::validationHelper(services, text);

    REQUIRE(parents);
    CHECK(validation.diagnostics.empty());
  }

  const auto variable = [](const cursiv::ParseResult& r, std::size_t i = 0) {
    const auto* f = as<ast::File>(r.value);
    return f && i < f->statements.size()
               ? as<ast::VariableDecl>(f->statements[i])
               : nullptr;
  };
  const auto initializer = [&](const cursiv::ParseResult& r,
                               std::size_t i = 0) -> const ast::Expr* {
    const auto* v = variable(r, i);
    return v && v->bindings.size() == 1 ? v->bindings[0]->initializer : nullptr;
  };
  {
    const auto r = parser.parse("var value: Module.Outer<Int>.Inner<String>\n",
                                cursiv::kNoCancel);
    const auto* v = variable(r);
    const auto* p =
        v ? as<ast::IdentifierPattern>(v->bindings[0]->pattern) : nullptr;
    const auto* inner = p ? as<ast::NamedType>(p->type) : nullptr;
    const auto* outer = inner ? inner->qualifier : nullptr;
    const auto* module = outer ? outer->qualifier : nullptr;
    CHECK(inner && inner->name == "Inner" && inner->genericArgs.size() == 1 &&
          outer && outer->name == "Outer" && outer->genericArgs.size() == 1 &&
          module && module->name == "Module" && !module->qualifier &&
          inner->parent == p && outer->parent == inner &&
          module->parent == outer);
  }
  {
    const auto r = parser.parse(
        "let x: Module.Value.Type = Module.Value.self\n", cursiv::kNoCancel);
    const auto* v = variable(r);
    const auto* p =
        v ? as<ast::IdentifierPattern>(v->bindings[0]->pattern) : nullptr;
    const auto* type = p ? as<ast::MetatypeType>(p->type) : nullptr;
    const auto* value = type ? as<ast::NamedType>(type->base) : nullptr;
    const auto* expr = as<ast::SelfPostfixExpr>(initializer(r));
    CHECK(value && value->name == "Value" && value->qualifier &&
          value->qualifier->name == "Module" && expr &&
          as<ast::MemberExpr>(expr->base));
  }
  {
    const auto r = parser.parse(
        "func f() async throws(MyError) -> Int { return try await g() }\n",
        cursiv::kNoCancel);
    const auto* f = as<ast::File>(r.value);
    const auto* fn = f ? as<ast::FunctionDecl>(f->statements[0]) : nullptr;
    const auto* thrown = fn ? as<ast::NamedType>(fn->thrownType) : nullptr;
    const auto* ret =
        fn && fn->body.size() == 1 ? as<ast::ReturnStmt>(fn->body[0]) : nullptr;
    const auto* attempt = ret ? as<ast::TryExpr>(ret->value) : nullptr;
    const auto* wait = attempt ? as<ast::AwaitExpr>(attempt->operand) : nullptr;
    CHECK(fn && fn->asyncKind == "async" && fn->throwsKind == "throws" &&
          thrown && thrown->name == "MyError" && attempt &&
          attempt->kind == "try" && wait && as<ast::CallExpr>(wait->operand));
  }
  {
    const auto r =
        parser.parse("let x = a + try? await f()\n", cursiv::kNoCancel);
    const auto* chain = as<ast::BinaryChainExpr>(initializer(r));
    const auto* op = chain && chain->items.size() == 1
                         ? as<ast::BinaryOp>(chain->items[0])
                         : nullptr;
    const auto* attempt = op ? as<ast::TryExpr>(op->operand) : nullptr;
    CHECK(op && op->op == "+" && attempt && attempt->kind == "try?" &&
          as<ast::AwaitExpr>(attempt->operand));
  }
  {
    const auto r = parser.parse("let s = \"  \\(value, radix: 16)   \"\n",
                                cursiv::kNoCancel);
    const auto* s = as<ast::StringLit>(initializer(r));
    CHECK(s && s->parts.size() == 3 && s->parts[0]->text == "  " &&
          s->parts[1]->interpolation && s->parts[1]->arguments.size() == 2 &&
          s->parts[1]->arguments[1]->label == "radix" &&
          as<ast::IntLit>(s->parts[1]->arguments[1]->value) &&
          s->parts[2]->text == "   ");
  }
  {
    const auto r = parser.parse("let `a b` = .foo.bar(1)\n", cursiv::kNoCancel);
    const auto* v = variable(r);
    const auto* p =
        v ? as<ast::IdentifierPattern>(v->bindings[0]->pattern) : nullptr;
    const auto* call = as<ast::CallExpr>(initializer(r));
    const auto* member = call ? as<ast::MemberExpr>(call->callee) : nullptr;
    const auto* base =
        member ? as<ast::ImplicitMemberExpr>(member->base) : nullptr;
    CHECK(p && p->name == "a b" && member && member->name == "bar" && base &&
          base->name == "foo");
  }
  {
    const auto r =
        parser.parse("let x = if flag { 1 } else { 2 }\n", cursiv::kNoCancel);
    const auto* expr = as<ast::ControlExpr>(initializer(r));
    const auto* branch = expr ? as<ast::IfStmt>(expr->statement) : nullptr;
    CHECK(branch && branch->conditions.size() == 1 && branch->thenBranch &&
          branch->elseBranch && branch->parent == expr);
  }
  for (const char* text :
       {"let x = \"\\q\"\n", "let x = \"\\u{D800}\"\n", "let x = - -value\n",
        "struct S { var x: Int { set async {} } }\n", "if let (x,y) {}\n"}) {
    cursiv::test::expectCleanParse(parser, text, text);
    const auto validation = cursiv::test::validationHelper(services, text);
    CHECK(!validation.diagnostics.empty());
  }
}
}  // namespace native_regressions
