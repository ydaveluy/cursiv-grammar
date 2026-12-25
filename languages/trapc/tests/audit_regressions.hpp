#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "trapc/ast.hpp"
#include "trapc/generated/Trapc/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = trapc::generated::Trapc::createParser();

  namespace ast = trapc::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser, "[[nodiscard]] int f() __attribute__((pure)); [[deprecated]];");

  auto* u = as<ast::TranslationUnit>(r.value);
  auto* d =
      u && !u->items.empty() ? as<ast::Declaration>(u->items[0]) : nullptr;
  auto* standalone =
      u && u->items.size() == 2 ? as<ast::AttributeDecl>(u->items[1]) : nullptr;
  CHECK(d && d->specifiers && d->specifiers->attributes.size() == 1 &&
        !d->declarators.empty() &&
        d->declarators[0]->declarator->attributes.size() == 1 && standalone &&
        standalone->attributes.size() == 1);

  // The same specifiers start a declaration and a function.
  const auto file = cursiv::test::expectCleanParse(
      *parser,
      "static int *f(int a), g = 1; static int *f(int a) { return 0; } "
      "struct S; T x; __extension__ T y() {}");
  const auto* unit = as<ast::TranslationUnit>(file.value);
  REQUIRE(unit);
  std::string kinds;
  for (auto* item : unit->items) {
    if (const auto* function = as<ast::FunctionDef>(item)) {
      CHECK(function->specifiers && function->body);
      kinds += "function " + std::string(function->declarator->name) + "; ";
    } else if (const auto* declaration = as<ast::Declaration>(item)) {
      CHECK(declaration->specifiers);
      kinds += "declaration";
      for (const auto* one : declaration->declarators)
        kinds += " " + std::string(one->declarator->name);
      kinds += "; ";
    }
  }
  CHECK(kinds ==
        "declaration f g; function f; declaration; declaration x; "
        "function y; ");
}
}  // namespace audit_regressions
