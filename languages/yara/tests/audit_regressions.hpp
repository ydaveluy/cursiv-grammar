#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "yara/ast.hpp"
#include "yara/generated/Yara/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = yara::generated::Yara::createParser();

  namespace ast = yara::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "import \"pe\"\nrule a { strings: $s = \"a\\\"b\" condition: "
      "pe.imports(\"KERNEL32.dll\", \"CreateFileA\") }");

  auto* d = as<ast::Document>(r.value);
  ast::RuleDecl* rule = nullptr;
  if (d)
    for (const auto& declaration : d->declarations)
      if (auto candidate = std::get_if<ast::RuleDecl*>(&declaration)) {
        rule = *candidate;
        break;
      }
  auto* call = rule ? as<ast::CallExpr>(rule->condition) : nullptr;
  auto* member = call ? as<ast::MemberExpr>(call->callee) : nullptr;
  CHECK(call && call->args.size() == 2 && member &&
        as<ast::Literal>(member->field) &&
        as<ast::Literal>(member->field)->text == "imports");
}
}  // namespace audit_regressions
