#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "velocity/ast.hpp"
#include "velocity/generated/Velocity/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = velocity::generated::Velocity::createParser();

  namespace ast = velocity::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "  hello $name world\n#set($x = (1 + 2) * 3)\n#if(1 < 2 == 3 < 4)x#end");

  auto* b = as<ast::Block>(r.value);
  CHECK(b && !b->atoms.empty() &&
        std::get<std::string_view>(b->atoms[0]) == "  hello ");
  auto prose = cursiv::test::expectCleanParse(*parser, "a $name. next");
  auto* text = as<ast::Block>(prose.value);
  CHECK(text && text->atoms.size() == 4 &&
        std::holds_alternative<std::string_view>(text->atoms[2]) &&
        std::get<std::string_view>(text->atoms[2]) == "." &&
        std::get<std::string_view>(text->atoms[3]) == " next");
  cursiv::test::expectCleanParse(
      *parser,
      "#foreach( $n in [1, 2, 3] )\n#if( $n == 2 )\n#break\n#end\n#end\n");
  auto words = cursiv::test::expectCleanParse(
      *parser, "#macro(m $a $b = null $c=@w)x#end");
  std::string defaults;
  for (const auto* node : words.nodes())
    if (const auto* d = cursiv::ast_cast<ast::DefaultExpr>(node))
      if (const auto* w = cursiv::ast_cast<ast::IdExpr>(d->fallback))
        defaults += std::string(w->name) + ";";
  CHECK(defaults == "null;@w;");
}
}  // namespace audit_regressions
