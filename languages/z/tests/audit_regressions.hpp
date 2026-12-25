#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "z/ast.hpp"
#include "z/generated/Z/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = z::generated::Z::createParser();

  namespace ast = z::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser, "─ function ( _ ⊞ _ ) └\n─ r == a ⊞ b + c └\n");

  auto* d = as<ast::Specification>(r.value);
  auto* op = d && d->items.size() == 2 ? as<ast::OperatorTemplate>(d->items[0])
                                       : nullptr;
  CHECK(op && op->text.find("_ ⊞ _") != std::string_view::npos);
  auto* def =
      d && d->items.size() == 2 ? as<ast::HorizontalDef>(d->items[1]) : nullptr;
  auto* seq = def ? as<ast::OperatorSequence>(def->value) : nullptr;
  CHECK(seq && seq->steps.size() == 2 && seq->steps[0]->op == "⊞" &&
        seq->steps[1]->op == "+");

  // A toolkit prefix word is an operator before its operand; it is a name in
  // an argument, with a suffix, and before an infix operator.
  r = cursiv::test::expectCleanParse(*parser,
                                     "─ a == dom f x └\n─ b == f dom x └\n"
                                     "─ c == dom.f x └\n─ d == dom ∪ last └\n");
  d = as<ast::Specification>(r.value);
  REQUIRE(d && d->items.size() == 4);
  const auto value = [&](std::size_t item) {
    return as<ast::HorizontalDef>(d->items[item])->value;
  };
  const auto* applied = as<ast::Prefix>(value(0));
  CHECK(applied && applied->op == "dom" &&
        as<ast::Application>(applied->operand));
  const auto* outer = as<ast::Application>(value(1));
  const auto* inner = outer ? as<ast::Application>(outer->func) : nullptr;
  const auto* argument = inner ? as<ast::NameRef>(inner->arg) : nullptr;
  CHECK(argument && argument->name == "dom");
  const auto* chain = as<ast::Application>(value(2));
  const auto* selected = chain ? as<ast::Selection>(chain->func) : nullptr;
  CHECK(selected && as<ast::NameRef>(selected->operand));
  const auto* both = as<ast::Infix>(value(3));
  CHECK(both && as<ast::NameRef>(both->left) && as<ast::NameRef>(both->right));
}
}  // namespace audit_regressions
