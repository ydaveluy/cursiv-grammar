// The moo language: its grammar.
#pragma once

#include <string>
#include <string_view>
#include <utility>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "moo/ast.hpp"

namespace moo {

inline constexpr auto strip_quotes = [](std::string_view t) {
  using Result = cursiv::ConversionResult<std::string>;
  if (t.size() < 2 || t.front() != '"' || t.back() != '"')
    return Result::err("A string literal needs opening and closing quotes.");
  const auto body = t.substr(1, t.size() - 2);
  if (body.find('\\') == body.npos) return Result::ok(std::string(body));
  std::string out;
  out.reserve(body.size());
  for (std::size_t i = 0; i < body.size(); ++i) {
    if (body[i] == '\\' && i + 1 < body.size()) ++i;
    out += body[i];
  }
  return Result::ok(std::move(out));
};

struct Moo : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  // Disabled client commands are semicolon lines outside @program. Inside
  // a program, semicolons terminate statements and never hide later code.
  struct COMMENT : terminal<lit<";"> + some(cr<R"(^\r\n)">)> {};

  // Native1.8 keywords are case-insensitive and cannot name program variables.
  static constexpr auto Reserved =
      ikw<"if"> | ikw<"else"> | ikw<"elseif"> | ikw<"endif"> | ikw<"for"> |
      ikw<"in"> | ikw<"endfor"> | ikw<"fork"> | ikw<"endfork"> | ikw<"return"> |
      ikw<"while"> | ikw<"endwhile"> | ikw<"try"> | ikw<"except"> |
      ikw<"finally"> | ikw<"endtry"> | ikw<"ANY"> | ikw<"break"> |
      ikw<"continue"> | ikw<"E_NONE"> | ikw<"E_TYPE"> | ikw<"E_DIV"> |
      ikw<"E_PERM"> | ikw<"E_PROPNF"> | ikw<"E_VERBNF"> | ikw<"E_VARNF"> |
      ikw<"E_INVIND"> | ikw<"E_RECMOVE"> | ikw<"E_MAXREC"> | ikw<"E_RANGE"> |
      ikw<"E_ARGS"> | ikw<"E_NACC"> | ikw<"E_INVARG"> | ikw<"E_QUOTA"> |
      ikw<"E_FLOAT">;

  // Program identifiers must not absorb multiplication or logical-not.
  // Client command patterns retain the imported wildcard spellings separately.
  struct WORD : terminal<!Reserved + cr<"a-zA-Z_"> + many(cr<"a-zA-Z0-9_">)> {};
  struct CLIENT_WORD : terminal<cr<"a-zA-Z"> + many(cr<"a-zA-Z0-9!_*">)> {};
  struct CLIENT_SYSNAME
      : terminal<lit<"$"> + option(cr<"a-zA-Z"> + many(cr<"a-zA-Z0-9!_*">))> {};
  struct SYSNAME
      : terminal<lit<"$"> + option(cr<"a-zA-Z_"> + many(cr<"a-zA-Z0-9_">))> {};
  struct STRINGLITERAL
      : terminal<as<strip_quotes>(
            lit<"\""> + many((lit<"\\"> + cr<R"(^\r\n)">) | cr<R"(^"\\\r\n)">) +
            lit<"\"">)> {};
  struct INTEGER : terminal<some(d)> {};
  static constexpr auto exponent = cr<"eE"> + option(cr<"+-">) + some(d);
  struct REAL : terminal<(((some(d) + lit<".", !lit<".">> + many(d)) |
                           (lit<"."> + some(d))) +
                          option(exponent)) |
                         (some(d) + exponent)> {};
  struct OBJREF : terminal<lit<"#"> + option(lit<"-">) + some(d)> {};
  struct PERMISSIONS : terminal<some(cr<"rcxd">)> {};

  struct ERROR_NAME
      : terminal<ikw<"E_NONE"> | ikw<"E_TYPE"> | ikw<"E_DIV"> | ikw<"E_PERM"> |
                 ikw<"E_PROPNF"> | ikw<"E_VERBNF"> | ikw<"E_VARNF"> |
                 ikw<"E_INVIND"> | ikw<"E_RECMOVE"> | ikw<"E_MAXREC"> |
                 ikw<"E_RANGE"> | ikw<"E_ARGS"> | ikw<"E_NACC"> |
                 ikw<"E_INVARG"> | ikw<"E_QUOTA"> | ikw<"E_FLOAT">> {};

  struct AND : terminal<as<ast::Operator::logical_and>(lit<"&&">)> {};

  struct POW : terminal<as<ast::Operator::power>(lit<"^">)> {};

  // The name of a variable, a property or a verb.
  static constexpr auto Identifier = ref<WORD> | ikw<"do">;
  static constexpr auto Name = Identifier | ref<SYSNAME>;
  static constexpr auto ClientName = ref<CLIENT_WORD> | ref<CLIENT_SYSNAME>;
  static constexpr auto ClientNameOrString = ClientName | ref<STRINGLITERAL>;
  static constexpr auto ClientObject = ClientNameOrString | ref<OBJREF>;
  static constexpr auto CompareOps =
      as<ast::Operator::equal>(lit<"==">) |
      as<ast::Operator::not_equal>(lit<"!=">) |
      as<ast::Operator::greater_equal>(lit<">=">) |
      as<ast::Operator::less_equal>(lit<"<=">) |
      as<ast::Operator::greater>(lit<">">) | as<ast::Operator::less>(lit<"<">) |
      as<ast::Operator::in_>(ikw<"in">);

  struct Expression;
  struct SignedAtom;
  struct Atom;
  struct PropertyChain;
  struct VerbTarget;
  struct Statement;

  // Native LambdaMOO: exponentiation associates right; && and || share
  // one left-associative level. Unary operators bind tighter than power.
  struct BinaryExprRule
      : infix<SignedAtom, ast::BinaryExpr,
              levels(
                  right(ref<POW>),  //
                  left(as<ast::Operator::multiply>(lit<"*">) |
                       as<ast::Operator::divide>(lit<"/">) |
                       as<ast::Operator::modulo>(lit<"%">)),  //
                  left(as<ast::Operator::add>(lit<"+">) |
                       as<ast::Operator::subtract>(lit<"-">)),
                  left(CompareOps),
                  left(ref<AND> | as<ast::Operator::logical_or>(lit<"||">)))> {
  };

  // Native '?' and '|' are one non-associative level below &&/||.
  // Parenthesized expressions restart this level through Atom.
  struct Conditional
      : rule<
            ref<BinaryExprRule> +
            option(nest<ast::ConditionalExpr, &ast::ConditionalExpr::condition>(
                lit<"?"> +
                assign<&ast::ConditionalExpr::consequent>(ref<Expression>) +
                lit<"|"> +
                assign<&ast::ConditionalExpr::alternate>(
                    ref<BinaryExprRule>)))> {};

  // Assignment is an expression too: `f(name = value)`. A statement that
  // assigns is an AssignStmt, so no expression statement starts this way.
  struct AssignExpr
      : rule<create<ast::AssignExpr> +
             assign<&ast::AssignExpr::target>(ref<PropertyChain>) + lit<"="> +
             assign<&ast::AssignExpr::value>(ref<Expression>)> {};
  struct Expression : rule<ref<AssignExpr> | ref<Conditional>> {};

  struct SignedAtom
      : rule<create<ast::UnaryExpr>(
                 assign<&ast::UnaryExpr::op>(lit<"+"> | lit<"-">) +
                 assign<&ast::UnaryExpr::operand>(ref<SignedAtom>)) |
             create<ast::NotExpr>(
                 lit<"!"> + assign<&ast::NotExpr::operand>(ref<SignedAtom>)) |
             ref<Atom>> {};

  struct StringLit : rule<create<ast::StringLit> +
                          assign<&ast::StringLit::value>(ref<STRINGLITERAL>)> {
  };
  struct IntLit
      : rule<create<ast::IntLit> + assign<&ast::IntLit::value>(ref<INTEGER>)> {
  };
  struct RealLit
      : rule<create<ast::RealLit> + assign<&ast::RealLit::value>(ref<REAL>)> {};
  struct ErrorLit : rule<assign<&ast::ErrorLit::name>(ref<ERROR_NAME>)> {};
  struct ObjRef
      : rule<create<ast::ObjRef> + assign<&ast::ObjRef::text>(ref<OBJREF>)> {};
  struct List
      : rule<create<ast::ListExpr> + lit<"{"> +
             many(append<&ast::ListExpr::items>(ref<Expression>), lit<",">) +
             lit<"}">> {};
  struct FuncCall
      : rule<create<ast::FuncCall> + assign<&ast::FuncCall::name>(Name) +
             lit<"("> +
             many(append<&ast::FuncCall::args>(ref<Expression>), lit<",">) +
             lit<")">> {};
  // `:name(args)`, or `:(expression)(args)` for a computed verb name.
  static constexpr auto VerbSelector =
      lit<":"> +
      (assign<&ast::VerbCall::verb>(Identifier) |
       (lit<"("> + assign<&ast::VerbCall::verbExpr>(ref<Expression>) +
        lit<")">)) +
      lit<"("> + many(append<&ast::VerbCall::args>(ref<Expression>), lit<",">) +
      lit<")">;
  struct VerbCall
      : rule<create<ast::VerbCall> +
             assign<&ast::VerbCall::target>(ref<VerbTarget>) + VerbSelector> {};

  // `[index]` or `[from..to]`.
  struct Index
      : rule<ref<Expression> +
             option(nest<ast::RangeIndex, &ast::RangeIndex::from>(
                 lit<".."> + assign<&ast::RangeIndex::to>(ref<Expression>)))> {
  };
  // `.(expression)`: a computed property name.
  struct DynamicName
      : rule<lit<"("> + assign<&ast::DynamicName::name>(ref<Expression>) +
             lit<")">> {};

  template <auto NameShape>
  static constexpr auto PropertyStep =
      (lit<"."> + append<&ast::Property::path>(NameShape)) |
      (lit<"["> + append<&ast::Property::path>(ref<Expression>) + lit<"]">);
  static constexpr auto ProgramPropertyStep =
      (lit<"."> + append<&ast::Property::path>(Identifier | ref<DynamicName>)) |
      (lit<"["> + append<&ast::Property::path>(ref<Index>) + lit<"]">);
  template <auto Step, bool BareLiteral>
  static constexpr auto LiteralPropertyTail = [] {
    if constexpr (BareLiteral)
      return many(Step);
    else
      return some(Step);
  }();
  template <auto NameShape, auto Step, bool BareLiteral>
  static constexpr auto PropertyBody =
      create<ast::Property> +
      ((assign<&ast::Property::base>(NameShape) + many(Step)) |
       (flag<&ast::Property::stringBase>(
            assign<&ast::Property::base>(ref<STRINGLITERAL>)) +
        LiteralPropertyTail<Step, BareLiteral>) |
       (flag<&ast::Property::objectBase>(
            assign<&ast::Property::base>(ref<OBJREF>)) +
        LiteralPropertyTail<Step, BareLiteral>));
  struct PropertyChain : rule<PropertyBody<Name, ProgramPropertyStep, false>> {
  };
  struct VerbTarget : rule<PropertyBody<Name, ProgramPropertyStep, true>> {};
  struct ClientPropertyChain
      : rule<PropertyBody<ClientName, PropertyStep<ClientName>, true>> {};

  // Properties, indexes and further verb calls of a call, list or group.
  static constexpr auto value_steps =
      nest<ast::Property, &ast::Property::object>(some(ProgramPropertyStep));
  struct CallChain
      : rule<(ref<VerbCall> | ref<FuncCall> | ref<List> |
              (lit<"("> + ref<Expression> + lit<")">)) +
             option(value_steps) +
             many(nest<ast::VerbCall, &ast::VerbCall::target>(VerbSelector) +
                  option(value_steps))> {};

  struct Atom
      : rule<ref<StringLit> | ref<ErrorLit> | ref<CallChain> |
             ref<PropertyChain> | ref<IntLit> | ref<RealLit> | ref<ObjRef>> {};

  struct Condition : rule<lit<"("> + ref<Expression> + lit<")">> {};

  // A `;` alone is an empty statement: it builds nothing.
  template <auto Body>
  static constexpr auto statements =
      many(append<Body>(ref<Statement>) | lit<";">);

  struct ElseIfClause
      : rule<ikw<"elseif"> + assign<&ast::ElseIfClause::cond>(ref<Condition>) +
             statements<&ast::ElseIfClause::body>> {};
  struct IfStmt : rule<create<ast::IfStmt> + ikw<"if"> +
                       assign<&ast::IfStmt::cond>(ref<Condition>) +
                       statements<&ast::IfStmt::thenBody> +
                       many(append<&ast::IfStmt::elseIfs>(ref<ElseIfClause>)) +
                       option(flag<&ast::IfStmt::hasElse>(ikw<"else">) +
                              statements<&ast::IfStmt::elseBody>) +
                       ikw<"endif">> {};

  struct WhileStmt : rule<create<ast::WhileStmt> + ikw<"while"> +
                          option(assign<&ast::WhileStmt::name>(ref<WORD>)) +
                          assign<&ast::WhileStmt::cond>(ref<Condition>) +
                          statements<&ast::WhileStmt::body> + ikw<"endwhile">> {
  };

  struct DoStmt
      : rule<create<ast::DoStmt> + ikw<"do"> + statements<&ast::DoStmt::body> +
             ikw<"while"> + assign<&ast::DoStmt::cond>(ref<Condition>)> {};

  struct ForkStmt
      : rule<ikw<"fork"> + option(assign<&ast::ForkStmt::name>(ref<WORD>)) +
             lit<"("> + assign<&ast::ForkStmt::delay>(ref<Expression>) +
             lit<")"> + statements<&ast::ForkStmt::body> + ikw<"endfork">> {};

  struct ForStmt
      : rule<create<ast::ForStmt> + ikw<"for"> +
             assign<&ast::ForStmt::var>(Identifier) + ikw<"in"> +
             ((lit<"["> + assign<&ast::ForStmt::from>(ref<Expression>) +
               lit<".."> + assign<&ast::ForStmt::to>(ref<Expression>) +
               lit<"]">) |
              // Parentheses hold the whole list: the body follows them.
              assign<&ast::ForStmt::iterable>(ref<Condition> |
                                              (!lit<"("> + ref<Expression>))) +
             statements<&ast::ForStmt::body> + ikw<"endfor">> {};

  struct ExceptClause
      : rule<ikw<"except"> +
             option(assign<&ast::ExceptClause::variable>(ref<WORD>)) +
             lit<"("> +
             (flag<&ast::ExceptClause::any>(ikw<"ANY">) |
              some(append<&ast::ExceptClause::codes>(ref<Expression>),
                   lit<",">)) +
             lit<")"> + statements<&ast::ExceptClause::body>> {};
  struct TryStmt
      : rule<create<ast::TryStmt> + ikw<"try"> +
             statements<&ast::TryStmt::body> +
             (some(append<&ast::TryStmt::clauses>(ref<ExceptClause>)) |
              (flag<&ast::TryStmt::hasFinally>(ikw<"finally">) +
               statements<&ast::TryStmt::cleanup>) |
              // Keep the imported pedagogical unparenthesized handler form.
              (ikw<"except"> +
               assign<&ast::TryStmt::except>(ref<ClientPropertyChain>) +
               statements<&ast::TryStmt::handler>)) +
             ikw<"endtry">> {};
  struct LoopControlStmt
      : rule<(flag<&ast::LoopControlStmt::continue_>(ikw<"continue">) |
              ikw<"break">)+option(assign<&ast::LoopControlStmt::
                                              name>(ref<WORD>)) +
             lit<";">> {};

  // The targets of a scattering assignment: `name`, `?name = default` and
  // `@rest`.
  struct ScatterItem
      : rule<create<ast::ScatterItem> +
             ((flag<&ast::ScatterItem::optional>(lit<"?">) +
               assign<&ast::ScatterItem::name>(Identifier) +
               option(lit<"="> +
                      assign<&ast::ScatterItem::fallback>(ref<Expression>))) |
              (option(flag<&ast::ScatterItem::rest>(lit<"@">)) +
               assign<&ast::ScatterItem::name>(Identifier)))> {};
  struct Scatter
      : rule<lit<"{"> +
             some(append<&ast::Scatter::items>(ref<ScatterItem>), lit<",">) +
             lit<"}">> {};

  struct AssignStmt
      : rule<create<ast::AssignStmt> +
             assign<&ast::AssignStmt::target>(ref<PropertyChain> |
                                              ref<Scatter>) +
             lit<"="> + assign<&ast::AssignStmt::value>(ref<Expression>) +
             lit<";">> {};

  struct ReturnCmd
      : rule<create<ast::ReturnCommand> + ikw<"return"> +
             option(assign<&ast::ReturnCommand::value>(ref<Expression>))> {};

  struct CommandStmt : rule<create<ast::CommandStmt> +
                            assign<&ast::CommandStmt::command>(
                                ref<ReturnCmd> | ref<Conditional>) +
                            lit<";">> {};

  struct Statement
      : rule<ref<IfStmt> | ref<WhileStmt> | ref<DoStmt> | ref<ForStmt> |
             ref<ForkStmt> | ref<AssignStmt> | ref<TryStmt> |
             ref<LoopControlStmt> | ref<CommandStmt>> {};

  struct ProgramDecl
      : rule<create<ast::ProgramDecl> + ikw<"@program"> +
             assign<&ast::ProgramDecl::object>(ClientObject) + lit<":"> +
             assign<&ast::ProgramDecl::verb>(ClientName) +
             statements<&ast::ProgramDecl::body> + lit<".">> {};

  struct VerbDecl
      : rule<create<ast::VerbDecl> + ikw<"@verb"> +
             assign<&ast::VerbDecl::object>(ClientObject) + lit<":"> +
             assign<&ast::VerbDecl::verb>(ClientName) +
             some(append<&ast::VerbDecl::args>(ClientName)) +
             option(assign<&ast::VerbDecl::permissions>(ref<PERMISSIONS>))> {};

  struct PropertyDecl
      : rule<create<ast::PropertyDecl> +
             (ikw<"@property"> | ikw<"@prop">)+assign<
                 &ast::PropertyDecl::target>(ref<ClientPropertyChain>) +
             option(lit<"=">) +
             option(assign<&ast::PropertyDecl::value>(ref<Expression>)) +
             option(
                 assign<&ast::PropertyDecl::permissions>(ref<PERMISSIONS>))> {};

  struct RmPropertyDecl
      : rule<create<ast::RmPropertyDecl> +
             (ikw<"@rmproperty"> |
              ikw<"@rmprop">)+assign<&ast::RmPropertyDecl::name>(ClientName)> {
  };

  struct SetPropertyDecl
      : rule<create<ast::SetPropertyDecl> + ikw<"@set"> +
             assign<&ast::SetPropertyDecl::target>(ref<ClientPropertyChain>) +
             ikw<"to"> +
             assign<&ast::SetPropertyDecl::value>(ref<Expression>)> {};

  struct DisplayPropertyDecl
      : rule<create<ast::DisplayPropertyDecl> +
             (ikw<"@display"> | ikw<"@disp">)+assign<
                 &ast::DisplayPropertyDecl::target>(ref<ClientPropertyChain>)> {
  };

  struct KidsDecl : rule<create<ast::KidsDecl> + ikw<"@kids"> +
                         assign<&ast::KidsDecl::name>(ClientName)> {};

  struct ParentDecl : rule<create<ast::ParentDecl> + ikw<"@parent"> +
                           assign<&ast::ParentDecl::name>(ClientName)> {};

  struct DescribeDecl
      : rule<create<ast::DescribeDecl> + ikw<"@describe"> +
             assign<&ast::DescribeDecl::target>(ref<ClientPropertyChain>) +
             ikw<"as"> + assign<&ast::DescribeDecl::value>(ref<Expression>)> {};

  struct ContentsDecl : rule<create<ast::ContentsDecl> + ikw<"@contents"> +
                             assign<&ast::ContentsDecl::name>(ClientName)> {};

  struct NoteditDecl
      : rule<create<ast::NoteditDecl> + ikw<"@notedit"> +
             assign<&ast::NoteditDecl::target>(ref<ClientPropertyChain>)> {};

  struct CreateDecl
      : rule<create<ast::CreateDecl> + ikw<"@create"> +
             assign<&ast::CreateDecl::parent>(ref<CLIENT_SYSNAME>) +
             ikw<"called"> +
             some(append<&ast::CreateDecl::args>(ref<Expression>), lit<",">)> {
  };

  struct EditDecl
      : rule<create<ast::EditDecl> + ikw<"@edit"> +
             assign<&ast::EditDecl::target>(ref<ClientPropertyChain>)> {};

  // `object:verb`, a verb named by a command and not called.
  struct VerbRef : rule<create<ast::VerbCall> +
                        assign<&ast::VerbCall::target>(ref<VerbTarget>) +
                        lit<":"> + assign<&ast::VerbCall::verb>(Identifier)> {};
  struct AddAliasDecl
      : rule<create<ast::AddAliasDecl> + ikw<"@addalias"> +
             some(append<&ast::AddAliasDecl::names>(ClientName), lit<",">) +
             ikw<"to"> +
             assign<&ast::AddAliasDecl::target>(ref<Expression> |
                                                ref<VerbRef>)> {};

  struct Declaration
      : rule<ref<ProgramDecl> | ref<VerbDecl> | ref<PropertyDecl> |
             ref<RmPropertyDecl> | ref<SetPropertyDecl> |
             ref<DisplayPropertyDecl> | ref<KidsDecl> | ref<ParentDecl> |
             ref<DescribeDecl> | ref<ContentsDecl> | ref<NoteditDecl> |
             ref<CreateDecl> | ref<EditDecl> | ref<AddAliasDecl>> {};

  struct Prog : rule<create<ast::Prog> + many(ref<COMMENT>) +
                     some(append<&ast::Prog::declarations>(ref<Declaration>) +
                          many(ref<COMMENT>))> {};

  using entry = Prog;
  using ignored = WS;
};

}  // namespace moo
