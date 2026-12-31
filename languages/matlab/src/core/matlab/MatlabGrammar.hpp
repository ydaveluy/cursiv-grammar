// The matlab language: its grammar.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "matlab/ast.hpp"

namespace matlab {

inline constexpr auto undouble_string = [](std::string_view t) {
  const std::string_view body = t.substr(1, t.size() - 2);
  if (body.find('\'') == std::string_view::npos) return std::string(body);
  std::string out;
  out.reserve(body.size());
  for (std::size_t i = 0; i < body.size(); ++i) {
    out += body[i];
    if (body[i] == '\'') ++i;
  }
  return out;
};

struct Matlab : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \t)">)> {};
  // Not ignored: an eostmt (`,` `;` a line break) is significant grammar,
  // never skipped as trivia.
  struct CR : terminal<some(cr<R"(\r\n)">)> {};

  struct LINE_COMMENT : terminal<lit<"%"> + many(cr<R"(^\r\n)">)> {};
  struct CONTINUATION : terminal<lit<"..."> + many(cr<R"(^\r\n)">) + eol> {};
  static constexpr auto reserved =
      kw<"break", "case", "catch", "classdef", "continue", "else", "elseif",
         "end", "for", "function", "global", "if", "otherwise", "parfor",
         "persistent", "return", "spmd", "switch", "try", "while">;
  struct IDENTIFIER : terminal<!reserved + cr<"a-zA-Z"> + many(w)> {};
  // A word argument of the command syntax: `hold on`, `load data.mat`.
  struct COMMAND_WORD : terminal<cr<"a-zA-Z"> + many(cr<"^ \t\r\n,;%'=">)> {};

  static constexpr auto NumberBody =
      (some(d) + option(lit<".", !cr<R"(*/\^')">> + many(d))) |
      (lit<"."> + some(d));
  struct CONSTANT
      : terminal<as<double>(NumberBody +
                            option(cr<"eE"> + option(cr<"+-">) + some(d)))> {};

  // A single-quoted character vector ends on its physical line. Keeping
  // line breaks out also distinguishes adjacent transpose operators.
  struct STRING_LITERAL
      : terminal<as<undouble_string>(
            lit<"'"> + many(lit<"''"> | cr<R"(^'\r\n)">) + lit<"'">)> {};

  static constexpr auto Eostmt = lit<","> | lit<";"> | ref<CR>;
  static constexpr auto EndStatement = tight(Eostmt) | eof;

  // Every operator token hands its own constant over: the ladder below reads
  // `op`, never the spelling.

  static constexpr auto OpTranspose = lit<"'"> | lit<".'">;
  // In a row, a quote after a gap starts a string.
  static constexpr auto RowOpTranspose = (gap::none + lit<"'">) | lit<".'">;
  static constexpr auto OpPow = as<ast::Operator::power>(lit<"^">) |
                                as<ast::Operator::ewise_power>(lit<".^">);
  static constexpr auto OpMul = as<ast::Operator::multiply>(lit<"*">) |
                                as<ast::Operator::divide>(lit<"/">) |
                                as<ast::Operator::ldivide>(lit<"\\">) |
                                as<ast::Operator::ewise_multiply>(lit<".*">) |
                                as<ast::Operator::ewise_ldivide>(lit<".\\">) |
                                as<ast::Operator::ewise_rdivide>(lit<"./">);
  static constexpr auto OpAdd =
      as<ast::Operator::add>(lit<"+">) | as<ast::Operator::subtract>(lit<"-">);
  // In a row, a separated sign attached to its operand starts a column.
  static constexpr auto RowOpAdd =
      as<ast::Operator::add>((gap::none + lit<"+">) | (lit<"+"> + !gap::none)) |
      as<ast::Operator::subtract>((gap::none + lit<"-">) |
                                  (lit<"-"> + !gap::none));
  static constexpr auto OpRange = as<ast::Operator::range>(lit<":">);
  static constexpr auto OpRel = as<ast::Operator::less_equal>(lit<"<=">) |
                                as<ast::Operator::greater_equal>(lit<">=">) |
                                as<ast::Operator::less>(lit<"<">) |
                                as<ast::Operator::greater>(lit<">">) |
                                as<ast::Operator::equal>(lit<"==">) |
                                as<ast::Operator::not_equal>(lit<"~=">);
  static constexpr auto OpAnd = as<ast::Operator::logical_and>(lit<"&">);
  static constexpr auto OpOr = as<ast::Operator::logical_or>(lit<"|">);
  static constexpr auto OpShortAnd = as<ast::Operator::short_and>(lit<"&&">);
  static constexpr auto OpShortOr = as<ast::Operator::short_or>(lit<"||">);

  struct Expression;
  struct RowExpression;
  struct UnaryExpression;
  struct RowUnaryExpression;
  struct Statement;

  // `:` alone (the whole range along one dimension) or a full expression --
  // which may itself use the `:` ladder level, as in `a(1:5, :)`.
  struct IndexArg : rule<flag<&ast::IndexArg::all>(lit<":">) |
                         assign<&ast::IndexArg::value>(ref<Expression>)> {};

  template <auto Args>
  static constexpr auto argument = append<Args>(ref<IndexArg>);

  // `name(args)`: the same syntax MATLAB uses for indexing and for a call.
  template <auto Open>
  struct IndexExpr
      : rule<assign<&ast::IndexExpr::name>(ref<IDENTIFIER>) + Open +
             many(argument<&ast::IndexExpr::args>, lit<",">) + lit<")">> {};

  struct FunctionName : rule<some(ref<IDENTIFIER>, lit<".">)> {};

  struct FunctionHandle
      : rule<lit<"@"> + assign<&ast::FunctionHandle::name>(ref<FunctionName>)> {
  };

  static constexpr auto identifier_expression =
      create<ast::Ident>(assign<&ast::Ident::name>(ref<IDENTIFIER>));
  template <auto Open>
  static constexpr auto cell_body = nest<&ast::SubscriptExpr::object>(
      flag<&ast::SubscriptExpr::braces>(Open) +
      some(argument<&ast::SubscriptExpr::args>, lit<",">) + lit<"}">);
  template <auto Open>
  static constexpr auto round_body = nest<&ast::SubscriptExpr::object>(
      Open + many(argument<&ast::SubscriptExpr::args>, lit<",">) + lit<")">);
  // `.name`, or the dynamic field `.(expression)`.
  static constexpr auto member_suffix = nest<&ast::MemberExpr::object>(
      lit<"."> +
      (assign<&ast::MemberExpr::name>(ref<IDENTIFIER>) |
       (lit<"("> + assign<&ast::MemberExpr::dynamicName>(ref<Expression>) +
        lit<")">)));

  // The head rule bounds its CST before later suffixes wrap it.
  template <auto Open, auto Brace>
  struct HeadAccess
      : rule<(identifier_expression + (cell_body<Brace> | member_suffix)) |
             (ref<IndexExpr<Open>> + member_suffix)> {};
  template <auto Open, auto Brace>
  struct Access
      : rule<ref<HeadAccess<Open, Brace>> +
             many(cell_body<Brace> | round_body<Open> | member_suffix)> {};
  template <auto Open, auto Brace>
  static constexpr auto reference =
      ref<Access<Open, Brace>> | ref<IndexExpr<Open>> | identifier_expression;

  // Semicolons and line breaks separate rows. A quote touching a value
  // transposes it and starts no column.
  struct ArrayRow
      : rule<some(append<&ast::ArrayRow::elements>(ref<RowExpression>),
                  lit<","> | !(gap::none + ref<STRING_LITERAL>)) +
             option(lit<",">)> {};
  static constexpr auto RowSeparator = lit<";"> | ref<CR>;

  template <auto Rows>
  static constexpr auto array_rows =
      many(ref<CR>) +
      many(append<Rows>(ref<ArrayRow>), some(RowSeparator), trailing);

  template <auto Open, auto Brace>
  static constexpr auto primary_body =
      create<ast::ParenExpr>(lit<"("> +
                             assign<&ast::ParenExpr::inner>(ref<Expression>) +
                             lit<")">)  //
      | create<ast::ArrayLit>(lit<"["> + array_rows<&ast::ArrayLit::rows> +
                              lit<"]">)  //
      | create<ast::CellLit>(lit<"{"> + array_rows<&ast::CellLit::rows> +
                             lit<"}">)  //
      | reference<Open, Brace>          //
      | ref<FunctionHandle>             //
      // Valid inside an index only: the validator checks it.
      | create<ast::EndExpr>(kw<"end">)  //
      | create<ast::NumberLit>(
            assign<&ast::NumberLit::value>(ref<CONSTANT>) +
            option(gap::none + flag<&ast::NumberLit::imaginary>(
                                   lit<"i", !w> | lit<"j", !w>)))  //
      | create<ast::StringLit>(
            assign<&ast::StringLit::value>(ref<STRING_LITERAL>));
  struct PrimaryExpression : rule<primary_body<lit<"(">, lit<"{">>> {};
  // In a row, a gap before an opening delimiter starts a column.
  struct RowPrimaryExpression
      : rule<primary_body<gap::none + lit<"(">, gap::none + lit<"{">>> {};

  template <class Unary>
  static constexpr auto prefix_body = create<ast::UnaryExpr>(
      assign<&ast::UnaryExpr::op>(lit<"+"> | lit<"-"> | lit<"~">) +
      assign<&ast::UnaryExpr::operand>(ref<Unary>));
  struct PrefixExpression : rule<prefix_body<UnaryExpression>> {};
  // Power and transpose share one left-associative tier. A signed exponent
  // starts a unary expression without changing pure a^b^c left association.
  template <class Atom, class Prefix, auto Transpose>
  static constexpr auto power_body =
      ref<Atom> +
      many(nest<&ast::PostfixOpExpr::operand>(
               assign<&ast::PostfixOpExpr::op>(Transpose)) |
           nest<&ast::BinaryExpr::left>(
               assign<&ast::BinaryExpr::op>(OpPow) +
               assign<&ast::BinaryExpr::right>(ref<Prefix> | ref<Atom>)));
  struct PowerExpression
      : rule<power_body<PrimaryExpression, PrefixExpression, OpTranspose>> {};
  struct UnaryExpression : rule<ref<PrefixExpression> | ref<PowerExpression>> {
  };
  struct RowPrefixExpression : rule<prefix_body<RowUnaryExpression>> {};
  struct RowPowerExpression
      : rule<power_body<RowPrimaryExpression, RowPrefixExpression,
                        RowOpTranspose>> {};
  struct RowUnaryExpression
      : rule<ref<RowPrefixExpression> | ref<RowPowerExpression>> {};

  struct AnonymousFunction
      : rule<lit<"@"> + lit<"("> +
             many(append<&ast::AnonymousFunction::parameters>(ref<IDENTIFIER>),
                  lit<",">) +
             lit<")"> +
             assign<&ast::AnonymousFunction::body>(ref<Expression>)> {};

  // MathWorks' operator-precedence table, tightest to loosest: transpose and
  // power; unary; multiplication/division; addition/subtraction; colon;
  // relational (one tier, all six); element-wise AND; element-wise OR.
  template <auto Add>
  static constexpr auto ladder =
      levels(left(OpMul),    //
             left(Add),      //
             left(OpRange),  //
             left(OpRel),    //
             left(OpAnd),    //
             left(OpOr), left(OpShortAnd), left(OpShortOr));
  struct OperatorExpression
      : infix<UnaryExpression, ast::BinaryExpr, ladder<OpAdd>> {};
  struct RowOperatorExpression
      : infix<RowUnaryExpression, ast::BinaryExpr, ladder<RowOpAdd>> {};

  // An anonymous function owns the complete expression after its input list.
  struct Expression : rule<ref<AnonymousFunction> | ref<OperatorExpression>> {};
  struct RowExpression
      : rule<ref<AnonymousFunction> | ref<RowOperatorExpression>> {};

  struct GlobalStmt
      : rule<kw<"global"> +
             some(append<&ast::GlobalStmt::names>(ref<IDENTIFIER>)) +
             EndStatement> {};

  struct ClearStmt
      : rule<kw<"clear"> +
             some(append<&ast::ClearStmt::names>(ref<IDENTIFIER>)) +
             EndStatement> {};

  struct Target
      : rule<reference<lit<"(">, lit<"{">> |
             create<ast::ParenExpr>(
                 lit<"("> + assign<&ast::ParenExpr::inner>(ref<Target>) +
                 lit<")">)> {};
  struct IgnoredOutput : rule<create<ast::IgnoredOutput>(lit<"~">)> {};
  struct OutputRow : rule<some(append<&ast::ArrayRow::elements>(
                                   ref<Target> | ref<IgnoredOutput>),
                               lit<","> | !gap::none) +
                          option(lit<",">)> {};
  static constexpr auto output_list = create<ast::ArrayLit>(
      lit<"["> + append<&ast::ArrayLit::rows>(ref<OutputRow>) + lit<"]">);

  struct AssignStmt
      : rule<assign<&ast::AssignStmt::target>(ref<Target> | output_list) +
             lit<"="> + assign<&ast::AssignStmt::value>(ref<Expression>) +
             EndStatement> {};

  // A bare separator alone is a statement with nothing in it.
  struct ExprStmt
      : rule<((option(assign<&ast::ExprStmt::value>(ref<Expression>)) +
               tight(Eostmt)) |
              (assign<&ast::ExprStmt::value>(ref<Expression>) + eof))> {};

  // Command syntax: a name followed by words, each one a text argument.
  struct CommandStmt
      : rule<assign<&ast::CommandStmt::name>(ref<IDENTIFIER>) +
             some(append<&ast::CommandStmt::args>(ref<COMMAND_WORD>)) +
             EndStatement> {};

  struct ElseIfClause
      : rule<kw<"elseif"> + assign<&ast::ElseIfClause::cond>(ref<Expression>) +
             some(append<&ast::ElseIfClause::body>(ref<Statement>))> {};

  struct IfStmt
      : rule<kw<"if"> + assign<&ast::IfStmt::cond>(ref<Expression>) +
             some(append<&ast::IfStmt::thenBody>(ref<Statement>)) +
             many(append<&ast::IfStmt::elseIfs>(ref<ElseIfClause>)) +
             option(kw<"else"> +
                    some(append<&ast::IfStmt::elseBody>(ref<Statement>))) +
             kw<"end"> + EndStatement> {};

  struct WhileStmt
      : rule<kw<"while"> + assign<&ast::WhileStmt::cond>(ref<Expression>) +
             some(append<&ast::WhileStmt::body>(ref<Statement>)) + kw<"end"> +
             EndStatement> {};

  // The header's parentheses are optional and change nothing else: both
  // forms build the same node.
  struct ForStmt
      : rule<kw<"for"> +
             ((assign<&ast::ForStmt::var>(ref<IDENTIFIER>) + lit<"="> +
               assign<&ast::ForStmt::range>(ref<Expression>))  //
              | (lit<"("> + assign<&ast::ForStmt::var>(ref<IDENTIFIER>) +
                 lit<"="> + assign<&ast::ForStmt::range>(ref<Expression>) +
                 lit<")">)) +
             some(append<&ast::ForStmt::body>(ref<Statement>)) + kw<"end"> +
             EndStatement> {};

  struct BreakStmt : rule<create<ast::BreakStmt> + kw<"break"> + EndStatement> {
  };
  struct ReturnStmt
      : rule<create<ast::ReturnStmt> + kw<"return"> + EndStatement> {};

  struct ContinueStmt
      : rule<create<ast::ContinueStmt> + kw<"continue"> + EndStatement> {};
  static constexpr auto OutputNames = some(
      append<&ast::FunctionDef::outputs>(ref<IDENTIFIER>) + option(lit<",">));
  struct FunctionDef
      : rule<kw<"function"> +
             option(((lit<"["> + option(OutputNames) + lit<"]">) |
                     append<&ast::FunctionDef::outputs>(ref<IDENTIFIER>)) +
                    lit<"=">) +
             assign<&ast::FunctionDef::name>(ref<IDENTIFIER>) +
             option(lit<"("> +
                    many(append<&ast::FunctionDef::parameters>(ref<IDENTIFIER> |
                                                               lit<"~">),
                         lit<",">) +
                    lit<")">) +
             Eostmt + many(append<&ast::FunctionDef::body>(ref<Statement>)) +
             ((kw<"end"> + EndStatement) | eof)> {};

  // No statement starts with `end`, which closes a block.
  struct Statement
      : rule<!kw<"end"> + (ref<GlobalStmt> | ref<ClearStmt> | ref<AssignStmt> |
                           ref<ExprStmt> | ref<IfStmt> | ref<WhileStmt> |
                           ref<ForStmt> | ref<BreakStmt> | ref<ReturnStmt> |
                           ref<ContinueStmt> | ref<FunctionDef> |
                           ref<CommandStmt>)> {};

  struct File : rule<many(append<&ast::File::statements>(ref<Statement>))> {};

  using entry = File;
  using ignored = WS;
  using hidden = list<CONTINUATION, LINE_COMMENT>;
};

}  // namespace matlab
