#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "smtlibv2/ast.hpp"

namespace smtlibv2 {

inline constexpr auto undouble_dquote = [](std::string_view t) -> std::string {
  const std::string_view body = t.substr(1, t.size() - 2);
  if (body.find('"') == std::string_view::npos) return std::string(body);
  std::string out;
  out.reserve(body.size());
  for (std::size_t i = 0; i < body.size(); ++i) {
    out += body[i];
    if (body[i] == '"') ++i;
  }
  return out;
};

inline constexpr auto strip_bars = [](std::string_view t) {
  return t.substr(1, t.size() - 2);
};

struct Smtlibv2 : cursiv::GrammarSpec {
  // The Sym alphabet plus digits: what a symbol may continue with, and what a
  // keyword must not run into.
  static constexpr auto word_boundary = cr<"a-zA-Z0-9+=/*%?!$_~&^<>@.-">;
  static constexpr auto sym_first = cr<"a-zA-Z+=/*%?!$_~&^<>@.-">;

  struct WS : terminal<some(cr<R"(\t\n\r )">)> {};
  struct COMMENT : terminal<lit<";"> + many(cr<R"(^\n)">)> {};

  static constexpr auto digit = d;
  static constexpr auto numeral_body = lit<"0"> | (cr<"1-9"> + many(digit));

  struct NUMERAL : terminal<numeral_body> {};
  struct DECIMAL : terminal<numeral_body + lit<"."> + some(digit)> {};
  struct BINARY : terminal<lit<"#b"> + some(cr<"01">)> {};
  struct HEXADECIMAL : terminal<lit<"#x"> + some(cr<"0-9a-fA-F">)> {};

  struct STRING
      : terminal<as<undouble_dquote>(
            lit<"\""> +
            many(lit<"\"\""> | cr<R"(\t\n\r !#-~\u{80}-\u{10FFFF})">) +
            lit<"\"">)> {};
  struct QUOTED_SYMBOL
      : terminal<as<strip_bars>(
            lit<"|"> + many(cr<R"(\t\n\r -[]-{}-~\u{80}-\u{10FFFF})">) +
            lit<"|">)> {};
  struct UNDEF_SYMBOL : terminal<sym_first + many(word_boundary)> {};

  static constexpr auto Symbol = ref<UNDEF_SYMBOL> | ref<QUOTED_SYMBOL>;

  // Any ':'-keyword, predefined or user-chosen: command names and the general
  // reserved words are spelled at their own sites instead, since a symbol
  // never admits them.
  struct GenericKeyword : terminal<lit<":"> + sym_first + many(word_boundary)> {
  };

  struct Term;

  struct SpecConstant
      : rule<assign<&ast::SpecConstant::text>(ref<NUMERAL> | ref<DECIMAL> |
                                              ref<HEXADECIMAL> | ref<BINARY>) |
             flag<&ast::SpecConstant::isString>(
                 assign<&ast::SpecConstant::text>(ref<STRING>))> {};

  struct SExprList : rule<lit<"("> +
                          many(append<&ast::SExprList::items>(
                              ref<SpecConstant> | Symbol | ref<GenericKeyword> |
                              ref<SExprList>)) +
                          lit<")">> {};

  static constexpr auto s_expr_val =
      ref<SpecConstant> | Symbol | ref<GenericKeyword> | ref<SExprList>;
  // No bare keyword alternative here, unlike s_expr_val above.
  static constexpr auto attr_value =
      ref<SpecConstant> | Symbol | ref<SExprList>;

  static constexpr auto index_val = ref<NUMERAL> | Symbol;

  struct Identifier
      : rule<assign<&ast::Identifier::symbol>(Symbol) |
             (lit<"("> + kw<"_"> + assign<&ast::Identifier::symbol>(Symbol) +
              some(append<&ast::Identifier::indices>(index_val)) + lit<")">)> {
  };

  struct Sort : rule<assign<&ast::Sort::id>(ref<Identifier>) |
                     (lit<"("> + assign<&ast::Sort::id>(ref<Identifier>) +
                      some(append<&ast::Sort::args>(ref<Sort>)) + lit<")">)> {};

  struct QualIdentifier
      : rule<assign<&ast::QualIdentifier::id>(ref<Identifier>) |
             (lit<"("> + kw<"as"> +
              assign<&ast::QualIdentifier::id>(ref<Identifier>) +
              assign<&ast::QualIdentifier::ascribedSort>(ref<Sort>) +
              lit<")">)> {};

  struct Attribute
      : rule<assign<&ast::Attribute::keyword>(ref<GenericKeyword>) +
             option(assign<&ast::Attribute::value>(attr_value))> {};

  struct ConstTerm : rule<assign<&ast::ConstTerm::value>(ref<SpecConstant>)> {};

  struct IdentTerm : rule<assign<&ast::IdentTerm::id>(ref<QualIdentifier>)> {};

  struct AppTerm
      : rule<lit<"("> + assign<&ast::AppTerm::head>(ref<QualIdentifier>) +
             many(append<&ast::AppTerm::args>(ref<Term>)) + lit<")">> {};

  struct VarBinding
      : rule<lit<"("> + assign<&ast::VarBinding::name>(Symbol) +
             assign<&ast::VarBinding::value>(ref<Term>) + lit<")">> {};

  struct LetTerm
      : rule<lit<"("> + kw<"let"> + lit<"("> +
             many(append<&ast::LetTerm::bindings>(ref<VarBinding>)) + lit<")"> +
             assign<&ast::LetTerm::body>(ref<Term>) + lit<")">> {};

  struct SortedVar : rule<lit<"("> + assign<&ast::SortedVar::name>(Symbol) +
                          assign<&ast::SortedVar::sort>(ref<Sort>) + lit<")">> {
  };

  struct QuantTerm
      : rule<lit<"("> +
             (flag<&ast::QuantTerm::exists>(kw<"exists">) |
              kw<"forall">)+lit<"("> +
             many(append<&ast::QuantTerm::vars>(ref<SortedVar>)) + lit<")"> +
             assign<&ast::QuantTerm::body>(ref<Term>) + lit<")">> {};

  struct Pattern
      : rule<assign<&ast::Pattern::head>(Symbol) |
             (lit<"("> + assign<&ast::Pattern::head>(Symbol) +
              some(append<&ast::Pattern::args>(Symbol)) + lit<")">)> {};

  struct MatchCase
      : rule<lit<"("> + assign<&ast::MatchCase::pattern>(ref<Pattern>) +
             assign<&ast::MatchCase::body>(ref<Term>) + lit<")">> {};

  struct MatchTerm
      : rule<lit<"("> + kw<"match"> +
             assign<&ast::MatchTerm::scrutinee>(ref<Term>) + lit<"("> +
             many(append<&ast::MatchTerm::cases>(ref<MatchCase>)) + lit<")"> +
             lit<")">> {};

  struct AnnotTerm
      : rule<lit<"("> + kw<"!"> + assign<&ast::AnnotTerm::term>(ref<Term>) +
             many(append<&ast::AnnotTerm::attrs>(ref<Attribute>)) + lit<")">> {
  };

  struct Term
      : rule<ref<ConstTerm> | ref<LetTerm> | ref<QuantTerm> | ref<MatchTerm> |
             ref<AnnotTerm> | ref<AppTerm> | ref<IdentTerm>> {};

  // Theory declarations.

  struct SortSymbolDecl
      : rule<lit<"("> + assign<&ast::SortSymbolDecl::id>(ref<Identifier>) +
             assign<&ast::SortSymbolDecl::arity>(ref<NUMERAL>) +
             many(append<&ast::SortSymbolDecl::attrs>(ref<Attribute>)) +
             lit<")">> {};

  struct IdentFunDecl
      : rule<lit<"("> + assign<&ast::FunSymbolDecl::head>(ref<Identifier>) +
             some(append<&ast::FunSymbolDecl::sorts>(ref<Sort>)) +
             many(append<&ast::FunSymbolDecl::attrs>(ref<Attribute>)) +
             lit<")">> {};

  struct FunSymbolDecl
      : rule<(lit<"("> + assign<&ast::FunSymbolDecl::head>(ref<SpecConstant>) +
              append<&ast::FunSymbolDecl::sorts>(ref<Sort>) +
              many(append<&ast::FunSymbolDecl::attrs>(ref<Attribute>)) +
              lit<")">) |
             (lit<"("> +
              assign<&ast::FunSymbolDecl::head>(
                  kw<"NUMERAL", "DECIMAL", "string">) +
              append<&ast::FunSymbolDecl::sorts>(ref<Sort>) +
              many(append<&ast::FunSymbolDecl::attrs>(ref<Attribute>)) +
              lit<")">) |
             ref<IdentFunDecl>> {};

  struct ParFunSymbolDecl
      : rule<assign<&ast::ParFunSymbolDecl::decl>(ref<FunSymbolDecl>) |
             (lit<"("> + kw<"par"> + lit<"("> +
              some(append<&ast::ParFunSymbolDecl::params>(Symbol)) + lit<")"> +
              assign<&ast::ParFunSymbolDecl::decl>(ref<IdentFunDecl>) +
              lit<")">)> {};

  struct TheoryAttribute
      : rule<(kw<":sorts"> + lit<"("> +
              some(append<&ast::SortsAttr::decls>(ref<SortSymbolDecl>)) +
              lit<")">) |
             (kw<":funs"> + lit<"("> +
              some(append<&ast::FunsAttr::decls>(ref<ParFunSymbolDecl>)) +
              lit<")">) |
             (assign<&ast::TheoryTextAttr::keyword>(
                  kw<":sorts-description", ":funs-description", ":definition",
                     ":values", ":notes">) +
              assign<&ast::TheoryTextAttr::text>(ref<STRING>)) |
             assign<&ast::TheoryGenericAttr::attr>(ref<Attribute>)> {};

  struct TheoryDecl
      : rule<lit<"("> + kw<"theory"> + assign<&ast::TheoryDecl::name>(Symbol) +
             some(append<&ast::TheoryDecl::attrs>(ref<TheoryAttribute>)) +
             lit<")">> {};

  struct LogicAttribute
      : rule<(kw<":theories"> + lit<"("> +
              some(append<&ast::TheoriesAttr::theories>(Symbol)) + lit<")">) |
             (assign<&ast::LogicTextAttr::keyword>(
                  kw<":language", ":extensions", ":values", ":notes">) +
              assign<&ast::LogicTextAttr::text>(ref<STRING>)) |
             assign<&ast::LogicGenericAttr::attr>(ref<Attribute>)> {};

  struct Logic
      : rule<lit<"("> + kw<"logic"> + assign<&ast::Logic::name>(Symbol) +
             some(append<&ast::Logic::attrs>(ref<LogicAttribute>)) + lit<")">> {
  };

  // Scripts.

  struct SortDec : rule<lit<"("> + assign<&ast::SortDec::name>(Symbol) +
                        assign<&ast::SortDec::arity>(ref<NUMERAL>) + lit<")">> {
  };

  struct SelectorDec
      : rule<lit<"("> + assign<&ast::SelectorDec::name>(Symbol) +
             assign<&ast::SelectorDec::sort>(ref<Sort>) + lit<")">> {};

  struct ConstructorDec
      : rule<lit<"("> + assign<&ast::ConstructorDec::name>(Symbol) +
             many(append<&ast::ConstructorDec::selectors>(ref<SelectorDec>)) +
             lit<")">> {};

  struct DatatypeDec : rule<(lit<"("> +
                             many(append<&ast::DatatypeDec::constructors>(
                                 ref<ConstructorDec>)) +
                             lit<")">) |
                            (lit<"("> + kw<"par"> + lit<"("> +
                             some(append<&ast::DatatypeDec::params>(Symbol)) +
                             lit<")"> + lit<"("> +
                             many(append<&ast::DatatypeDec::constructors>(
                                 ref<ConstructorDec>)) +
                             lit<")"> + lit<")">)> {};

  struct FunctionDec
      : rule<lit<"("> + assign<&ast::FunctionDec::name>(Symbol) + lit<"("> +
             many(append<&ast::FunctionDec::params>(ref<SortedVar>)) +
             lit<")"> + assign<&ast::FunctionDec::result>(ref<Sort>) +
             lit<")">> {};

  struct FunctionDef
      : rule<assign<&ast::FunctionDef::name>(Symbol) + lit<"("> +
             many(append<&ast::FunctionDef::params>(ref<SortedVar>)) +
             lit<")"> + assign<&ast::FunctionDef::result>(ref<Sort>) +
             assign<&ast::FunctionDef::body>(ref<Term>)> {};

  struct PropLiteral
      : rule<assign<&ast::PropLiteral::symbol>(Symbol) |
             (lit<"("> + flag<&ast::PropLiteral::negated>(kw<"not">) +
              assign<&ast::PropLiteral::symbol>(Symbol) + lit<")">)> {};

  // Commands.

  struct SimpleCommand
      : rule<assign<&ast::SimpleCommand::name>(
            kw<"check-sat", "exit", "get-assertions", "get-assignment",
               "get-model", "get-proof", "get-unsat-assumptions",
               "get-unsat-core", "reset-assertions", "reset">)> {};

  struct AssertCommand
      : rule<kw<"assert"> + assign<&ast::AssertCommand::term>(ref<Term>)> {};

  struct CheckSatAssumingCommand
      : rule<kw<"check-sat-assuming"> + lit<"("> +
             many(append<&ast::CheckSatAssumingCommand::assumptions>(
                 ref<PropLiteral>)) +
             lit<")">> {};

  struct DeclareConstCommand
      : rule<kw<"declare-const"> +
             assign<&ast::DeclareConstCommand::name>(Symbol) +
             assign<&ast::DeclareConstCommand::sort>(ref<Sort>)> {};

  struct DeclareDatatypeCommand
      : rule<kw<"declare-datatype"> +
             assign<&ast::DeclareDatatypeCommand::name>(Symbol) +
             assign<&ast::DeclareDatatypeCommand::decl>(ref<DatatypeDec>)> {};

  struct DeclareDatatypesCommand
      : rule<kw<"declare-datatypes"> + lit<"("> +
             many(append<&ast::DeclareDatatypesCommand::sorts>(ref<SortDec>)) +
             lit<")"> + lit<"("> +
             many(append<&ast::DeclareDatatypesCommand::decls>(
                 ref<DatatypeDec>)) +
             lit<")">> {};

  struct DeclareFunCommand
      : rule<kw<"declare-fun"> + assign<&ast::DeclareFunCommand::name>(Symbol) +
             lit<"("> +
             many(append<&ast::DeclareFunCommand::params>(ref<Sort>)) +
             lit<")"> + assign<&ast::DeclareFunCommand::result>(ref<Sort>)> {};

  struct DeclareSortCommand
      : rule<kw<"declare-sort"> +
             assign<&ast::DeclareSortCommand::name>(Symbol) +
             assign<&ast::DeclareSortCommand::arity>(ref<NUMERAL>)> {};

  struct DefineFunCommand
      : rule<kw<"define-fun"> +
             assign<&ast::DefineFunCommand::def>(ref<FunctionDef>)> {};

  struct DefineFunRecCommand
      : rule<kw<"define-fun-rec"> +
             assign<&ast::DefineFunRecCommand::def>(ref<FunctionDef>)> {};

  struct DefineFunsRecCommand
      : rule<kw<"define-funs-rec"> + lit<"("> +
             many(append<&ast::DefineFunsRecCommand::decls>(ref<FunctionDec>)) +
             lit<")"> + lit<"("> +
             many(append<&ast::DefineFunsRecCommand::bodies>(ref<Term>)) +
             lit<")">> {};

  struct DefineSortCommand
      : rule<kw<"define-sort"> + assign<&ast::DefineSortCommand::name>(Symbol) +
             lit<"("> + many(append<&ast::DefineSortCommand::params>(Symbol)) +
             lit<")"> + assign<&ast::DefineSortCommand::body>(ref<Sort>)> {};

  struct EchoCommand
      : rule<kw<"echo"> + assign<&ast::EchoCommand::text>(ref<STRING>)> {};

  struct GetInfoCommand
      : rule<kw<"get-info"> +
             assign<&ast::GetInfoCommand::flag>(ref<GenericKeyword>)> {};

  struct GetOptionCommand
      : rule<kw<"get-option"> +
             assign<&ast::GetOptionCommand::keyword>(ref<GenericKeyword>)> {};

  struct GetValueCommand
      : rule<kw<"get-value"> + lit<"("> +
             some(append<&ast::GetValueCommand::terms>(ref<Term>)) + lit<")">> {
  };

  struct PopCommand
      : rule<kw<"pop"> +
             option(assign<&ast::PopCommand::count>(ref<NUMERAL>))> {};

  struct PushCommand
      : rule<kw<"push"> +
             option(assign<&ast::PushCommand::count>(ref<NUMERAL>))> {};

  struct SetInfoCommand
      : rule<kw<"set-info"> +
             assign<&ast::SetInfoCommand::attr>(ref<Attribute>)> {};

  struct SetLogicCommand
      : rule<kw<"set-logic"> + assign<&ast::SetLogicCommand::name>(Symbol)> {};

  struct SetOptionCommand
      : rule<kw<"set-option"> +
             assign<&ast::SetOptionCommand::option>(ref<Attribute>)> {};

  static constexpr auto command_body =
      ref<AssertCommand> | ref<SimpleCommand> | ref<CheckSatAssumingCommand> |
      ref<DeclareConstCommand> | ref<DeclareDatatypeCommand> |
      ref<DeclareDatatypesCommand> | ref<DeclareFunCommand> |
      ref<DeclareSortCommand> | ref<DefineFunCommand> |
      ref<DefineFunRecCommand> | ref<DefineFunsRecCommand> |
      ref<DefineSortCommand> | ref<EchoCommand> | ref<GetInfoCommand> |
      ref<GetOptionCommand> | ref<GetValueCommand> | ref<PopCommand> |
      ref<PushCommand> | ref<SetInfoCommand> | ref<SetLogicCommand> |
      ref<SetOptionCommand>;

  struct Command : rule<lit<"("> + command_body + lit<")">> {};

  struct Script : rule<many(append<&ast::Script::commands>(ref<Command>))> {};

  struct LogicDoc : rule<assign<&ast::LogicDoc::logic>(ref<Logic>)> {};

  struct TheoryDeclDoc
      : rule<assign<&ast::TheoryDeclDoc::decl>(ref<TheoryDecl>)> {};

  struct CheckSatResponse : rule<assign<&ast::CheckSatResponse::result>(
                                kw<"sat", "unsat", "unknown">)> {};
  struct EchoResponse : rule<assign<&ast::EchoResponse::text>(ref<STRING>)> {};
  struct SExprResponse : rule<assign<&ast::SExprResponse::value>(s_expr_val)> {
  };
  struct GeneralResponse
      : rule<(create<ast::SuccessResponse> + kw<"success">) |
             (create<ast::UnsupportedResponse> + kw<"unsupported">) |
             (lit<"("> + kw<"error"> +
              assign<&ast::ErrorResponse::message>(ref<STRING>) + lit<")">) |
             ref<CheckSatResponse> | ref<EchoResponse> | ref<SExprResponse>> {};
  struct ResponseDoc
      : rule<some(append<&ast::ResponseDoc::responses>(ref<GeneralResponse>))> {
  };
  struct Start : rule<ref<Script> | ref<LogicDoc> | ref<TheoryDeclDoc> |
                      ref<ResponseDoc>> {};

  using entry = Start;
  using ignored = list<WS, COMMENT>;
};

}  // namespace smtlibv2
