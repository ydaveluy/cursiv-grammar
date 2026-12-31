#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "typescript/ast.hpp"
#include "typescript/generated/TypeScript/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = typescript::generated::TypeScript::createParser();

  namespace ast = typescript::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "const n=5.; const f2=f<string>; const a=[,1,,]; const Ⅻ = 1; type S = "
      "unique symbol; const v=a as number + 1 * (2 + 3);");

  auto* f = as<ast::Program>(r.value);
  if (f && f->body.size() == 6) {
    auto* generic = as<ast::VarDecl>(f->body[1]);
    auto* instance =
        generic && !generic->declarations.empty()
            ? as<ast::InstantiationExpr>(generic->declarations[0]->init)
            : nullptr;
    CHECK(instance && instance->typeArgs.size() == 1 &&
          as<ast::Ident>(instance->expression));
    auto* d = as<ast::VarDecl>(f->body[2]);
    auto* ar = d && !d->declarations.empty()
                   ? as<ast::ArrayLit>(d->declarations[0]->init)
                   : nullptr;
    CHECK(ar && ar->elements.size() == 3 && as<ast::Elision>(ar->elements[0]) &&
          as<ast::Elision>(ar->elements[2]));
    auto* td = as<ast::TypeAliasDecl>(f->body[4]);
    auto* st = td ? as<ast::PredefinedType>(td->type) : nullptr;
    CHECK(st && st->unique);
    auto* vd = as<ast::VarDecl>(f->body[5]);
    auto* sum = vd && !vd->declarations.empty()
                    ? as<ast::BinaryExpr>(vd->declarations[0]->init)
                    : nullptr;
    auto* product = sum ? as<ast::BinaryExpr>(sum->right) : nullptr;
    auto* assertion = sum ? as<ast::AsExpr>(sum->left) : nullptr;
    CHECK(sum && sum->op == "+" && assertion && assertion->target && product &&
          product->op == "*");
    auto* group = product ? as<ast::BinaryExpr>(product->right) : nullptr;
    CHECK(group && group->op == "+");
  } else
    CHECK(!"six declarations");
  cursiv::test::expectCleanParse(*parser, "const x=5..toString();");

  cursiv::test::expectCleanParse(*parser,
                                 "const constⅫ = 1; const a‌ = 2;");

  auto ordinary = cursiv::test::expectCleanParse(
      *parser,
      "const x = a + 1 * 2; const y = a + 1 as "
      "number; const z = a as number as number + 1;");

  auto* normal = as<ast::Program>(ordinary.value);
  auto* decl = normal && normal->body.size() == 3
                   ? as<ast::VarDecl>(normal->body[0])
                   : nullptr;
  auto* sum = decl && !decl->declarations.empty()
                  ? as<ast::BinaryExpr>(decl->declarations[0]->init)
                  : nullptr;
  CHECK(sum && sum->op == "+" && as<ast::BinaryExpr>(sum->right) &&
        as<ast::BinaryExpr>(sum->right)->op == "*");
  auto* asserted = normal && normal->body.size() == 3
                       ? as<ast::VarDecl>(normal->body[1])
                       : nullptr;
  CHECK(asserted && !asserted->declarations.empty() &&
        as<ast::AsExpr>(asserted->declarations[0]->init));

  // `>` ends type arguments only where it is not part of an operator.
  const auto call = [&](const std::string& text) {
    const auto r = cursiv::test::expectCleanParse(*parser, text);
    const auto* program = as<ast::Program>(r.value);
    const auto* statement = program && program->body.size() == 1
                                ? as<ast::ExprStmt>(program->body[0])
                                : nullptr;
    const auto* made =
        statement ? as<ast::CallExpr>(statement->expression) : nullptr;
    return made ? made->args.size() : 0;
  };
  for (const std::string text :
       {"f(a<b, c>=d);", "f(a<b, c>>d);", "f(a < b, c > -d);",
        "f(a < b, c > +d);", "f(a<b, c>d);"})
    CHECK(call(text) == 2);
  CHECK(call("f(a<b, c>(d));") == 1);
  CHECK(call("f(a<b<c>>(d));") == 1);
}
}  // namespace audit_regressions
