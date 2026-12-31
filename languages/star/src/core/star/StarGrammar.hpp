#pragma once
#include "cursiv/grammar/GrammarSpec.hpp"
#include "star/ast.hpp"
namespace star {
inline constexpr std::string_view heading_name(std::string_view text) {
  return text.substr(5);
}
struct Star : cursiv::GrammarSpec {
  static constexpr auto space = cr<" \t\r\n\v\f">;
  static constexpr auto nonspace = ~space;
  static constexpr auto boundary = !nonspace;
  static constexpr auto quoteEnd = boundary | &cr<"[]{}:,">;
  struct WS : terminal<some(cr<" \t\v\f"> | (eol + !lit<";">))> {};
  struct COMMENT : terminal<lit<"#"> + many(cr<"^\r\n">)> {};
  struct DATA : terminal<as<heading_name>(cursiv::detail::Lit<"data_", true>{} +
                                          many(nonspace))> {};
  struct SAVE : terminal<as<heading_name>(cursiv::detail::Lit<"save_", true>{} +
                                          some(nonspace))> {};
  struct SAVE_END : terminal<cursiv::detail::Lit<"save_", true>{} + boundary> {
  };
  struct LOOP : terminal<cursiv::detail::Lit<"loop_", true>{} + boundary> {};
  struct STOP : terminal<cursiv::detail::Lit<"stop_", true>{} + boundary> {};
  struct GLOBAL : terminal<cursiv::detail::Lit<"global_", true>{} + boundary> {
  };
  struct DATANAME : terminal<lit<"_"> + many(nonspace)> {};
  struct STRING1
      : terminal<lit<"'"> + many(!(lit<"'"> + quoteEnd) + cr<"^\r\n">) +
                 lit<"'"> + quoteEnd> {};
  struct STRING2
      : terminal<lit<"\""> + many(!(lit<"\""> + quoteEnd) + cr<"^\r\n">) +
                 lit<"\""> + quoteEnd> {};
  struct TRIPLE1 : terminal<through(lit<"'''">, lit<"'''">)> {};
  struct TRIPLE2 : terminal<through(lit<"\"\"\"">, lit<"\"\"\"">)> {};
  struct TEXT : terminal<eol + lit<";"> + many(!(eol + lit<";">)+any) + eol +
                         lit<";">> {};
  static constexpr auto bareStart = !(cursiv::detail::Lit<"data_", true>{} |
                                      cursiv::detail::Lit<"save_", true>{} |
                                      cursiv::detail::Lit<"global_", true>{}) +
                                    !ref<LOOP> + !ref<STOP> + !cr<"_#\"'[]{}">;
  struct LITERAL : terminal<bareStart + some(cr<"^ \t\r\n\v\f[]{}">)> {};
  struct ATOM
      : terminal<bareStart + !lit<","> + some(cr<"^ \t\r\n\v\f[]{},">)> {};
  struct String : rule<assign<&ast::StringLit::raw>(
                      ref<TRIPLE1> | ref<TRIPLE2> | ref<STRING1> |
                      ref<STRING2> | ref<TEXT>)> {};
  struct Literal : rule<assign<&ast::Literal::text>(ref<LITERAL>)> {};
  struct DelimitedValue;
  struct Atom : rule<assign<&ast::Literal::text>(ref<ATOM>)> {};
  struct List : rule<lit<"["> +
                     many(append<&ast::List::values>(ref<DelimitedValue>) +
                          option(lit<",">)) +
                     lit<"]">> {};
  struct TableEntry
      : rule<assign<&ast::TableEntry::key>(ref<String>) + lit<":"> +
             option(assign<&ast::TableEntry::value>(ref<DelimitedValue>))> {};
  struct Table : rule<lit<"{"> +
                      many(append<&ast::Table::entries>(ref<TableEntry>) +
                           option(lit<",">)) +
                      lit<"}">> {};
  struct DelimitedValue
      : rule<ref<String> | ref<Atom> | ref<List> | ref<Table>> {};
  struct Scalar : rule<ref<String> | ref<Literal> | ref<List> | ref<Table>> {};
  struct Stop : rule<create<ast::Stop>(ref<STOP>)> {};
  struct NestedHeader;
  static constexpr auto headerBody =
      ref<LOOP> +
      many(append<&ast::LoopHeader::items>(ref<DATANAME> | ref<NestedHeader>));
  struct LoopHeader : rule<headerBody> {};
  struct NestedHeader
      : rule<headerBody + option(flag<&ast::LoopHeader::closed>(ref<STOP>))> {};
  struct Loop
      : rule<assign<&ast::Loop::header>(ref<LoopHeader>) +
             many(append<&ast::Loop::values>(ref<Scalar> | ref<Stop>))> {};
  struct Value : rule<ref<Scalar> | ref<Loop>> {};
  struct KeyVal : rule<assign<&ast::KeyVal::name>(ref<DATANAME>) +
                       option(assign<&ast::KeyVal::value>(ref<Value>))> {};
  struct SaveFrame;
  static constexpr auto element = ref<KeyVal> | ref<SaveFrame> | ref<Loop>;
  struct SaveFrame
      : rule<assign<&ast::SaveFrame::name>(ref<SAVE>) +
             many(append<&ast::Content::elements>(element)) +
             option(flag<&ast::SaveFrame::closed>(ref<SAVE_END>))> {};
  struct DataBlock : rule<assign<&ast::DataBlock::name>(ref<DATA>) +
                          many(append<&ast::Content::elements>(element))> {};
  struct Global
      : rule<create<ast::Global>(
            ref<GLOBAL> + many(append<&ast::Content::elements>(element)))> {};
  struct Doc
      : rule<many(append<&ast::Doc::blocks>(ref<DataBlock> | ref<Global>)) +
             eof> {};
  using entry = Doc;
  using ignored = list<WS, COMMENT>;
};
}  // namespace star
