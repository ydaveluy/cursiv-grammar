#pragma once
#include <iterator>
#include <string>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "squirrel/ast.hpp"
#include "squirrel/generated/Squirrel/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = squirrel::generated::Squirrel::createParser();

  namespace ast = squirrel::ast;
  cursiv::test::expectCleanParse(*parser,
                                 "local xs = [\n1,\n2\n]\nlocal y = "
                                 "foo(\n1,\n2\n)\nlocal z = (\n1 +\n2\n)\n");

  auto rhs = [&](const cursiv::ParseResult& result) -> ast::Expr* {
    const auto* root = result.valueAs<ast::Chunk>();
    const auto* decl = root && root->body.size() == 1
                           ? cursiv::ast_cast<ast::LocalVarDecl>(root->body[0])
                           : nullptr;
    return decl && decl->vars.size() == 1 ? decl->vars[0]->init : nullptr;
  };
  for (const char* source :
       {"local x = a && b in c;", "local x = a == b in c;"}) {
    const auto result = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* outer = cursiv::ast_cast<ast::BinaryExpr>(rhs(result));
    const auto* inner =
        outer ? cursiv::ast_cast<ast::BinaryExpr>(outer->right) : nullptr;
    CHECK(outer && inner && inner->op == "in");
  }
  const auto logic = parser->parse("local x = a && b && c;", cursiv::kNoCancel);
  const auto* logical = cursiv::ast_cast<ast::BinaryExpr>(rhs(logic));
  CHECK(logical && cursiv::ast_cast<ast::BinaryExpr>(logical->right));
  const auto ternary =
      parser->parse("local x = a ? b : c = d;", cursiv::kNoCancel);
  const auto* conditional = cursiv::ast_cast<ast::CondExpr>(rhs(ternary));
  CHECK(conditional &&
        cursiv::ast_cast<ast::AssignExpr>(conditional->elseValue));
  const auto json = cursiv::test::expectCleanParse(
      *parser, "local x = {\"a\": 1, @\"b\": 2};");
  const auto* table = cursiv::ast_cast<ast::TableExpr>(rhs(json));
  CHECK(table && table->items.size() == 2);
  if (table && table->items.size() == 2) {
    const auto* item = std::get<ast::KeyValue*>(table->items[1]);
    const auto* key =
        std::holds_alternative<ast::Expr*>(item->key)
            ? cursiv::ast_cast<ast::StringLit>(std::get<ast::Expr*>(item->key))
            : nullptr;
    CHECK(key && key->value == "b" && key->verbatim);
  }
  for (const char* value : {"000", "0X2A", "'0'", "'\\n'", "'\\x41'"}) {
    const std::string source = std::string("local x = ") + value + ";";
    const auto result = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* integer = cursiv::ast_cast<ast::IntLit>(rhs(result));
    CHECK(integer && integer->text == value);
  }
  const auto array =
      cursiv::test::expectCleanParse(*parser, "local x = [1 2,3];");
  const auto* items = cursiv::ast_cast<ast::ArrayExpr>(rhs(array));
  CHECK(items && items->items.size() == 3);
  const auto function = cursiv::test::expectCleanParse(
      *parser, "local f = function[env](x,) { return\n42; };\n");
  const auto* fn = cursiv::ast_cast<ast::FunctionExpr>(rhs(function));
  const auto* body = fn ? cursiv::ast_cast<ast::BlockStmt>(fn->body) : nullptr;
  const auto* ret = body && body->body.size() == 2
                        ? cursiv::ast_cast<ast::ReturnStmt>(body->body[0])
                        : nullptr;
  CHECK(fn && fn->environment && fn->params.size() == 1 && body && ret &&
        !ret->value);
  for (const char* source :
       {"local f = @[env](x,) x;", "function f[env](x,) { yield; }",
        "class C { constructor[env](x,) {} }",
        "try\n{ throw 1; }\ncatch (\ne\n)\n{}",
        "function defaults(a,b=1) {}"}) {
    cursiv::test::expectCleanParse(*parser, source, source);
  }
  for (const char* source :
       {"local x = .5;", "local x = \"\\q\";", "local x = [,];",
        "local x = [a []];", "a++ (b);", "if (a) b c;",
        "local x = [-a++\n[b]];", "x = @() a++\n[b]", "if (a) { }; else b",
        "if (a) { }\n; else b", "if (a) (b) else ; c",
        "try const A = 1 catch (e) { }"}) {
    const auto result = parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  // A `-` that starts a line continues an expression and nothing else.
  for (const auto& [source, statements] :
       {std::pair{"local a\n  -x()\n", 2}, std::pair{"local a\n \n-x()\n", 2},
        std::pair{"if (a) { b() }\n  -x()\n", 2},
        std::pair{"function f() { }\n  -x()\n", 2},
        std::pair{"while (a) { }\n  -x()\n", 2},
        std::pair{"const D = 1\n  -x()\n", 2}, std::pair{"return\n  -1\n", 2},
        std::pair{"x = a\n  -b\n", 1}, std::pair{"x = a\n-b\n", 1},
        std::pair{"x = a\n  --b\n", 2}}) {
    const auto result = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* chunk = cursiv::ast_cast<ast::Chunk>(result.value);
    CHECK(chunk && std::ssize(chunk->body) == statements);
  }
  // A statement ends with a `}`, a `;` or a line that nothing continues.
  for (const auto& [source, statements] :
       {std::pair{"const\nA\n=\n1\nb\n", 2}, std::pair{"a\n(b)\n.c\n", 1},
        std::pair{"a\n++b\n", 2}, std::pair{"a++\n(b)\n", 2},
        std::pair{"a /*\n*/ ++\nb\n", 2}, std::pair{"if\n(a)\nb\nelse\nc\n", 1},
        std::pair{"if (a); b\n", 2}, std::pair{"if (a)\n{ }-b()\n", 2},
        std::pair{"if (a) b\n; else { } c\n", 2},
        std::pair{"if (a) b = { } else c\n", 1},
        std::pair{"try const A = 1\ncatch (e) { } b\n", 2},
        std::pair{"for (;;)\n{ } function f() { } { a }{ b } c\n", 5}}) {
    const auto result = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* chunk = cursiv::ast_cast<ast::Chunk>(result.value);
    CHECK(chunk && std::ssize(chunk->body) == statements);
  }
  for (const auto& [source, size] :
       {std::pair{"local x = [a (b), c];", 2},
        std::pair{"local x = [a++ (b), c];", 3},
        std::pair{"local x = [a++ ++b, c];", 3},
        std::pair{"local x = [a\n++b, c];", 3},
        std::pair{"local x = [-a++ (b), c];", 2}}) {
    const auto result = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* values = cursiv::ast_cast<ast::ArrayExpr>(rhs(result));
    CHECK(values && std::ssize(values->items) == size);
  }
  for (const auto& [source, hasValue] : {std::pair{"return /*\n*/ a\n", true},
                                         std::pair{"return // c\na\n", false},
                                         std::pair{"return; a\n", false}}) {
    const auto result = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* chunk = cursiv::ast_cast<ast::Chunk>(result.value);
    const auto* exit = chunk && !chunk->body.empty()
                           ? cursiv::ast_cast<ast::ReturnStmt>(chunk->body[0])
                           : nullptr;
    CHECK(exit && (exit->value != nullptr) == hasValue);
  }
  const auto lines = cursiv::test::expectCleanParse(
      *parser, "local x = a // c\n|| b\n  // d\n  ? 1\n  : 2\n");
  const auto* cond = cursiv::ast_cast<ast::CondExpr>(rhs(lines));
  const auto* either =
      cond ? cursiv::ast_cast<ast::BinaryExpr>(cond->cond) : nullptr;
  CHECK(either && either->op == "||" &&
        cursiv::ast_cast<ast::IntLit>(cond->elseValue));
  const auto names =
      cursiv::test::expectCleanParse(*parser, "local\n  a,\n  b = 2\n");
  const auto* chunk = cursiv::ast_cast<ast::Chunk>(names.value);
  const auto* locals = chunk && chunk->body.size() == 1
                           ? cursiv::ast_cast<ast::LocalVarDecl>(chunk->body[0])
                           : nullptr;
  CHECK(locals && locals->vars.size() == 2 && locals->vars[1]->init);
}
}  // namespace audit_regressions
