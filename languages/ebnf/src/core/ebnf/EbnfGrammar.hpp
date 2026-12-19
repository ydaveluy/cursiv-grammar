// The ebnf language: its grammar. Plain BNF plus `[optional]`,
// `{zero-or-more}` and `(one-or-more)` grouping.
#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "ebnf/ast.hpp"

namespace ebnf {

struct Ebnf : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};

  // First char a letter; each further char is a letter, digit, hyphen or
  // space -- a one-letter name and a run of words are both representable.
  struct ID : terminal<cr<"A-Za-z"> + many(cr<"A-Za-z0-9 -">)> {};

  // `<name>` is one token (blanks allowed inside) valued by its name; the text
  // after it tells a rule's left side (`::=` follows) from a reference.
  static constexpr auto idName = [](std::string_view text) {
    text.remove_prefix(text.find_first_not_of(" \t\r\n", 1));
    return text.substr(0, text.find_first_of("\t\r\n>"));
  };
  static constexpr auto bracketedId = lit<"<"> + many(cr<R"( \t\r\n)">) +
                                      cr<"A-Za-z"> + many(cr<"A-Za-z0-9 -">) +
                                      many(cr<R"( \t\r\n)">) + lit<">">;
  static constexpr auto beforeDefinition = many(cr<R"( \t\r\n)">) + lit<"::=">;
  struct RULE_ID : terminal<as<idName>(bracketedId + &beforeDefinition)> {};
  struct REF_ID : terminal<as<idName>(bracketedId + !beforeDefinition)> {};

  struct Optional;
  struct ZeroOrMore;
  struct OneOrMore;
  struct Text;
  struct Id;

  static constexpr auto element =
      ref<Optional> | ref<ZeroOrMore> | ref<OneOrMore> | ref<Text> | ref<Id>;

  struct Alternative
      : rule<many(append<&ast::Alternative::elements>(element))> {};

  struct Optional
      : rule<lit<"["> +
             some(append<&ast::Optional::alternatives>(ref<Alternative>),
                  lit<"|">) +
             lit<"]">> {};

  struct ZeroOrMore
      : rule<lit<"{"> +
             some(append<&ast::ZeroOrMore::alternatives>(ref<Alternative>),
                  lit<"|">) +
             lit<"}">> {};

  struct OneOrMore
      : rule<lit<"("> +
             some(append<&ast::OneOrMore::alternatives>(ref<Alternative>),
                  lit<"|">) +
             lit<")">> {};

  struct Text : rule<assign<&ast::Text::value>(ref<ID>)> {};

  struct Id : rule<assign<&ast::Id::name>(ref<REF_ID>)> {};

  struct RuleId : rule<assign<&ast::Id::name>(ref<RULE_ID>)> {};

  struct Rule : rule<assign<&ast::Rule::lhs>(ref<RuleId>) + lit<"::="> +
                     some(append<&ast::Rule::alternatives>(ref<Alternative>),
                          lit<"|">)> {};

  struct Document : rule<many(append<&ast::Document::rules>(ref<Rule>))> {};

  using entry = Document;
  using ignored = WS;
};

}  // namespace ebnf
