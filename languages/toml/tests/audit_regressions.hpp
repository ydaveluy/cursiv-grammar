#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "toml/ast.hpp"
#include "toml/generated/Toml/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = toml::generated::Toml::createParser();

  namespace ast = toml::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser, "\"a.b\" = 1\na.b = 2\ns = \"\"\"say \"hello\"\"\"\"\n");

  auto* d = as<ast::Document>(r.value);
  auto* t = d && !d->tables.empty() ? d->tables[0] : nullptr;
  CHECK(t && t->entries.size() == 3 && t->entries[0]->key->parts.size() == 1 &&
        t->entries[0]->key->parts[0] == "a.b" &&
        t->entries[1]->key->parts.size() == 2);
}
}  // namespace audit_regressions
