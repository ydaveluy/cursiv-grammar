#pragma once
#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "wat/ast.hpp"
#include "wat/generated/Wat/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = wat::generated::Wat::createParser();

  namespace ast = wat::ast;
  cursiv::test::expectCleanParse(*parser,
                                 "(module (; outer (; inner ;) end ;) )");

  // A name after a folded block is its label; a flat instruction takes every
  // immediate after it, its clauses included.
  const auto result = cursiv::test::expectCleanParse(
      *parser, "(func (block $out i32.const 1 br 2 (type 0) $x drop) (loop))");
  const auto* script = result.valueAs<ast::Script>();
  REQUIRE(script && script->fields.size() == 1);
  const auto& body = std::get<ast::Func*>(script->fields[0])->body;
  REQUIRE(body.size() == 2);
  CHECK(body[0]->op == "block" && body[0]->name == "$out");
  REQUIRE(body[0]->args.size() == 3);
  const auto* constant = std::get<ast::Instr*>(body[0]->args[0]);
  const auto* branch = std::get<ast::Instr*>(body[0]->args[1]);
  CHECK(constant->op == "i32.const" && constant->args.size() == 1);
  CHECK(branch->op == "br");
  REQUIRE(branch->args.size() == 3);
  CHECK(std::get<std::string>(branch->args[0]) == "2");
  CHECK(std::get<ast::Instr*>(branch->args[1])->op == "type");
  CHECK(std::get<ast::Use*>(branch->args[2])->target.refText == "$x");
  CHECK(std::get<ast::Instr*>(body[0]->args[2])->op == "drop");
  CHECK(body[1]->op == "loop" && body[1]->name.empty() &&
        body[1]->args.empty());
}
}  // namespace audit_regressions
