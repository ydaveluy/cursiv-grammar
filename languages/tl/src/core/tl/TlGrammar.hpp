#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "tl/ast.hpp"

namespace tl {

struct Tl : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \r\n\t)">)> {};
  struct ATOMIC : terminal<some(cr<"a-z">)> {};
  struct OR : terminal<lit<"∨">> {};

  static constexpr auto tense =
      as<ast::Tense::always>(lit<"G">) | as<ast::Tense::was>(lit<"H">);

  // The tense operators bind loosest: `G p ∨ q` reads `G (p ∨ q)`.
  struct Operand;
  struct Proposition
      : infix<Operand, ast::Or,
              levels(left(ref<OR>), prefix<&ast::TenseOp::tense,
                                           &ast::TenseOp::operand>(tense))> {};

  // A tense operator right after `⌐`, which the operator levels do not reach.
  struct NotTense : rule<create<ast::TenseOp>(
                        assign<&ast::TenseOp::tense>(tense) +
                        assign<&ast::TenseOp::operand>(ref<Proposition>))> {};

  struct Operand
      : rule<create<ast::Bottom>(lit<"⊥">) |
             create<ast::AtomicProp>(
                 assign<&ast::AtomicProp::name>(ref<ATOMIC>)) |
             create<ast::Group>(lit<"("> +
                                assign<&ast::Group::inner>(ref<Proposition>) +
                                lit<")">) |
             create<ast::Not>(lit<"⌐"> + assign<&ast::Not::operand>(
                                             ref<Operand> | ref<NotTense>)) |
             create<ast::Missing>> {};

  struct File : rule<assign<&ast::Formula::value>(ref<Proposition>)> {};

  using entry = File;
  using ignored = WS;
};

}  // namespace tl
