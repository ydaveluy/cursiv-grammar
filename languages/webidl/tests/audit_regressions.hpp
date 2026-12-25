#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "webidl/ast.hpp"
#include "webidl/generated/Webidl/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = webidl::generated::Webidl::createParser();

  namespace ast = webidl::ast;
  auto r =
      cursiv::test::expectCleanParse(*parser, "[A, A()] interface Foo {};");

  auto* d = as<ast::Document>(r.value);
  CHECK(d && d->definitions.size() == 1 &&
        d->definitions[0]->attrs.size() == 2 &&
        !d->definitions[0]->attrs[0]->hasArguments &&
        d->definitions[0]->attrs[1]->hasArguments);

  // The first list goes to the member or the argument, a second to its type.
  auto lists = cursiv::test::expectCleanParse(*parser, R"(
    interface I {
      [A] long f();
      [A, B] [C] long g();
      getter [C] long h([A] [C] long x, [A] long y, optional [C] long z);
    };
    typedef [C] long T;
  )");
  auto* listed = as<ast::Document>(lists.value);
  REQUIRE(listed && listed->definitions.size() == 2);
  auto* iface = as<ast::Interface>(listed->definitions[0]);
  auto* alias = as<ast::Typedef>(listed->definitions[1]);
  REQUIRE(iface && iface->members.size() == 3 && alias);
  auto* f = as<ast::Operation>(iface->members[0]);
  auto* g = as<ast::Operation>(iface->members[1]);
  auto* h = as<ast::Operation>(iface->members[2]);
  REQUIRE(f && g && h && h->params.size() == 3);
  CHECK(f->attrs.size() == 1 && f->returnType->attrs.empty());
  CHECK(g->attrs.size() == 2 && g->returnType->attrs.size() == 1 &&
        g->returnType->attrs[0]->name == "C");
  CHECK(h->attrs.empty() && h->returnType->attrs.size() == 1);
  CHECK(h->params[0]->attrs.size() == 1 &&
        h->params[0]->type->attrs.size() == 1);
  CHECK(h->params[1]->attrs.size() == 1 && h->params[1]->type->attrs.empty());
  CHECK(h->params[2]->attrs.empty() && h->params[2]->type->attrs.size() == 1);
  CHECK(alias->attrs.empty() && alias->type->attrs.size() == 1);
  // A third list, or a type named like the member's keyword, is refused.
  for (const char* text : {"interface I { [A] [B] [C] long f(); };",
                           "interface I { [A] attribute f(); };"})
    CHECK(!parser->parse(text, cursiv::kNoCancel).diagnostics.empty());
}
}  // namespace audit_regressions
