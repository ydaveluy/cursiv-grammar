#pragma once
#include <string_view>
#include <unordered_set>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "joss/ast.hpp"
namespace joss_native_followup {
template <class Language>
void run(const Language& language) {
  namespace a = joss::ast;

  constexpr std::string_view source =
      R"joss(Type .035-1.2, 7·3, 2*3*2, |4-7|, "JOSS is easy-to-use".
2.01 Set b(1,1) = .5.
2.02 To part 3 if n ≠ 0.
2.03 Demand x as "value?".
Type 2+2, .035-1.2 in form 1.
Delete b(1,1).
Let P(n) = prod[k=1(1)n:k].
Type min[17.5, 1/2, -5, sqrt(2)], sum[1,2,3].
Form 1:
_    __.___
)joss";
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* root = result.template valueAs<a::Program>();
  CHECK(root && root->statements.size() == 9);

  bool multiply = false, power = false, absolute = false, decimal = false,
       text = false;
  bool subscript = false, step = false, conditional = false, prompt = false,
       form = false;
  bool layout = false, removed = false, formula = false, range = false,
       bracket = false, sum = false;
  for (const auto* node : result.nodes()) {
    if (const auto* p = cursiv::ast_cast<a::BinMath>(node)) {
      multiply |= p->op == a::MathOp::mul;
      const auto* left = cursiv::ast_cast<a::BinMath>(p->left);
      power |=
          p->op == a::MathOp::power && left && left->op == a::MathOp::power;
    }
    if (const auto* p = cursiv::ast_cast<a::AbsoluteMath>(node))
      absolute |= p->inner && p->inner->parent == p;
    if (const auto* p = cursiv::ast_cast<a::NumberLit>(node))
      decimal |= p->value == .035;
    if (const auto* p = cursiv::ast_cast<a::TypeDataContent>(node))
      for (const auto& item : p->items)
        if (const auto* s = std::get_if<std::string_view>(&item))
          text |= *s == "JOSS is easy-to-use";
    if (const auto* p = cursiv::ast_cast<a::Variable>(node))
      subscript |= p->name == "b" && p->index && p->secondIndex &&
                   p->secondIndex->parent == p;
    if (const auto* p = cursiv::ast_cast<a::IndirectStmt>(node))
      step |= p->stepNumber == "2.01";
    if (const auto* p = cursiv::ast_cast<a::ToCmd>(node))
      conditional |=
          cursiv::ast_cast<a::IfCond>(p->cond) && p->cond->parent == p;
    if (const auto* p = cursiv::ast_cast<a::DemandCmd>(node))
      prompt |= p->prompt && *p->prompt == "value?";
    if (const auto* p = cursiv::ast_cast<a::TypeFormContent>(node))
      form |= p->vars.size() == 2 && cursiv::ast_cast<a::BinMath>(p->vars[0]) &&
              p->form && p->form->number == "1";
    if (const auto* p = cursiv::ast_cast<a::FormStmt>(node))
      layout |=
          p->partNumber == "1" && p->layout && *p->layout == "_    __.___";
    if (const auto* p = cursiv::ast_cast<a::DeleteValCmd>(node))
      removed |= p->vars.size() == 1 && p->vars[0]->secondIndex;
    if (const auto* p = cursiv::ast_cast<a::LetCmd>(node))
      formula |= p->assignment && p->assignment->target->name == "P";
    if (const auto* p = cursiv::ast_cast<a::RangeCall>(node))
      range |= p->fn == a::NaryFn::prod_ && p->range &&
               p->range->var->name == "k" && p->value && p->value->parent == p;
    if (const auto* p = cursiv::ast_cast<a::NaryCall>(node)) {
      bracket |= p->fn == a::NaryFn::min_ && p->rest.size() == 3;
      sum |= p->fn == a::NaryFn::sum_ && p->rest.size() == 2;
    }
  }
  CHECK(multiply && power && absolute && decimal && text);
  CHECK(subscript && step && conditional && prompt && form && layout &&
        removed);
  CHECK(formula && range && bracket && sum);
  if (root && !result.cst().recovered()) {
    std::unordered_set<const cursiv::AstNode*> seen;
    bool owned = true;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &node &&
                     result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *root);
    CHECK(owned && seen.size() == result.nodes().size());
  }
  for (const auto example : {"1.1 To part 2 if n = 0.", "Type 2*3.",
                             "Type 7•3.", "Type min[17.5, 1/2, -5, sqrt(2)].",
                             "Type _, n, P(n).", "Delete all values."}) {
    cursiv::test::expectCleanParse(*language.language.parser, example, example);
  }
}
}  // namespace joss_native_followup
