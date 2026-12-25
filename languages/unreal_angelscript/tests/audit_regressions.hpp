#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "unrealangelscript/ast.hpp"
#include "unrealangelscript/generated/UnrealAngelscript/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = unrealangelscript::generated::UnrealAngelscript::createParser();

  namespace ast = unrealangelscript::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser, "void Test() { TArray<int32> Values = TArray<int32>(); }");

  auto* script = as<ast::Script>(r.value);
  auto* f = script && !script->items.empty()
                ? as<ast::FunctionDef>(script->items[0])
                : nullptr;
  auto* d = f && f->body && !f->body->items.empty()
                ? as<ast::VarDecl>(f->body->items[0])
                : nullptr;
  auto* init = d && !d->declarators.empty()
                   ? as<ast::ExprInit>(d->declarators[0]->init)
                   : nullptr;
  auto* c = init ? as<ast::ConstructExpr>(init->value) : nullptr;
  auto* type = c ? as<ast::GenericTypeSpec>(c->type) : nullptr;
  CHECK(type && type->name == "TArray" && type->args.size() == 1);
  for (const char* source :
       {"void Test() { int x = a >> b; }", "void Test() { int x = a << b; }",
        "void Test() { TArray<TArray<int32>> Values; int x = a < b >> c; }"}) {
    cursiv::test::expectCleanParse(*parser, source, source);
  }
  for (const char* source :
       {"void Test() { int x = a > > b; }", "void Test() { int x = a < < b; }",
        "void Test() { int x = a >/*gap*/> b; }"}) {
    const auto shift = parser->parse(source, cursiv::kNoCancel);
    CHECK(!shift.accepted || shift.cst().recovered() ||
          !shift.diagnostics.empty());
  }
}
}  // namespace audit_regressions
