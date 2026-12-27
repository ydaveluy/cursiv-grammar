// The fol language: its grammar -- first-order logic formulas, one per
// non-blank line.
#pragma once

#include <string>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "fol/ast.hpp"

namespace fol {

inline constexpr auto strip_sigil = [](std::string_view text) {
  text.remove_prefix(1);
  if (text.find_first_of(" \t") == text.npos) return std::string(text);
  std::string out;
  out.reserve(text.size());
  for (const char c : text)
    if (c != ' ' && c != '\t') out += c;
  return out;
};

struct Fol : cursiv::GrammarSpec {
  struct WHITESPACE : terminal<some(cr<R"( \t)">)> {};
  struct ENDLINE : terminal<some(cr<R"(\r\n)">)> {};

  static constexpr auto nameChars = many(cr<"0-9a-zA-Z \t">);
  struct VARIABLE : terminal<as<strip_sigil>(lit<"?"> + nameChars)> {};
  struct PRED_CONSTANT : terminal<as<strip_sigil>(lit<"_"> + nameChars)> {};
  struct IND_CONSTANT : terminal<as<strip_sigil>(lit<"#"> + nameChars)> {};
  struct FUNC_CONSTANT : terminal<as<strip_sigil>(lit<"."> + nameChars)> {};

  // Spellings as the grammar defines them, not standard logic notation:
  // CONJ lexes '\/', DISJ lexes '^'.
  struct CONJ : terminal<as<ast::BinOp::conj>(lit<"\\/">)> {};
  struct DISJ : terminal<as<ast::BinOp::disj>(lit<"^">)> {};

  struct Variable : rule<assign<&ast::Variable::name>(ref<VARIABLE>)> {};

  struct FuncCall;

  struct Term : rule<create<ast::IndConstant>(
                         assign<&ast::IndConstant::name>(ref<IND_CONSTANT>))  //
                     | ref<Variable>                                          //
                     | ref<FuncCall>> {};

  struct FuncCall
      : rule<assign<&ast::FuncCall::func>(ref<FUNC_CONSTANT>) + lit<"("> +
             some(append<&ast::FuncCall::args>(ref<Term>), lit<",">) +
             lit<")">> {};

  static constexpr auto Connective = ref<CONJ> | ref<DISJ> |
                                     as<ast::BinOp::impl>(lit<"->">) |
                                     as<ast::BinOp::bicond>(lit<"<->">);
  template <class Right>
  static constexpr auto Joined =
      nest<ast::BinaryFormula, &ast::BinaryFormula::left>(
          assign<&ast::BinaryFormula::op>(Connective) +
          assign<&ast::BinaryFormula::right>(ref<Right>));

  template <class Scope>
  static constexpr auto Quantified =
      create<ast::ForallFormula>(
          kw<"Forall"> + lit<"("> +
          assign<&ast::ForallFormula::variable>(ref<Variable>) + lit<")"> +
          assign<&ast::ForallFormula::formula>(ref<Scope>)) |
      create<ast::ExistsFormula>(
          kw<"Exists"> + lit<"("> +
          assign<&ast::ExistsFormula::variable>(ref<Variable>) + lit<")"> +
          assign<&ast::ExistsFormula::formula>(ref<Scope>));
  template <class Scope>
  static constexpr auto Negated = create<ast::Negation>(
      lit<"!"> + assign<&ast::Negation::formula>(ref<Scope>));

  struct Atom;
  struct Formula;

  // An operand that no connective splits.
  struct Single : rule<Negated<Single> | Quantified<Single> | ref<Atom>> {};
  // What goes on to the end of the formula around it. The last connective after
  // a `!` stands outside the negation: `!a^b->c` is `(!(a^b))->c`.
  struct Tail : rule<(Negated<Formula> + Joined<Single>) | Negated<Single> |
                     Quantified<Formula>> {};
  struct Formula
      : rule<(ref<Atom> + many(Joined<Atom>) + option(Joined<Tail>)) |
             ref<Tail>> {};

  struct Atom
      : rule<create<ast::PredicateAtom>(
                 assign<&ast::PredicateAtom::pred>(ref<PRED_CONSTANT>) +
                 lit<"("> +
                 some(append<&ast::PredicateAtom::args>(ref<Term>),
                      lit<",">) +
                 lit<")">)  //
             | create<ast::EqualityAtom>(
                   assign<&ast::EqualityAtom::left>(ref<Term>) + lit<"="> +
                   assign<&ast::EqualityAtom::right>(ref<Term>))> {};

  struct Condition : rule<some(append<&ast::Condition::formulas>(ref<Formula>),
                               ref<ENDLINE>) +
                          many(ref<ENDLINE>)> {};

  using entry = Condition;
  using ignored = WHITESPACE;
};

}  // namespace fol
