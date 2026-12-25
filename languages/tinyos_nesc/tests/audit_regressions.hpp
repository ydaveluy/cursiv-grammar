#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "tinyosnesc/ast.hpp"
#include "tinyosnesc/generated/TinyosNesc/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = tinyosnesc::generated::TinyosNesc::createParser();

  namespace ast = tinyosnesc::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "generic configuration C(typedef T, int n) {} implementation {}\ngeneric "
      "module M(typedef T) {} implementation {}");

  auto* d = as<ast::Document>(r.value);
  auto* c = d && d->components.size() == 2
                ? as<ast::Configuration>(d->components[0])
                : nullptr;
  auto* m = d && d->components.size() == 2 ? as<ast::Module>(d->components[1])
                                           : nullptr;
  CHECK(c && c->hasParameters &&
        c->parameters.find("n") != std::string_view::npos && m &&
        m->hasParameters && m->parameters.find("T") != std::string_view::npos);
}
}  // namespace audit_regressions
