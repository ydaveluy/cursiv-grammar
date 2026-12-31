// The joss language: its grammar.
#pragma once

#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "joss/ast.hpp"

namespace joss {

inline constexpr auto unquote = [](std::string_view t) {
  using Result = cursiv::ConversionResult<std::string_view>;
  if (t.size() < 2 || (t.front() != '"' && t.front() != '\'') ||
      t.back() != t.front())
    return Result::err("Expected a quoted JOSS string.");
  return Result::ok(t.substr(1, t.size() - 2));
};
inline constexpr auto form_layout = [](std::string_view t) {
  using Result = cursiv::ConversionResult<std::string_view>;
  const auto line = t.find_first_of("\r\n");
  if (line == t.npos)
    return Result::err("Expected a new line before the form layout.");
  t.remove_prefix(line + (t.substr(line).starts_with("\r\n") ? 2 : 1));
  if (t.empty()) return Result::err("Expected a form layout.");
  return Result::ok(t);
};

struct Joss : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};

  static constexpr auto NzDigit = cr<"1-9">;
  static constexpr auto DecimalPart = some(d);
  static constexpr auto IntPart = lit<"0"> | (NzDigit + option(DecimalPart));
  static constexpr auto PartNumberBody = NzDigit + option(IntPart);

  struct NUMBER
      : terminal<as<double>(option(cr<"+-">) +
                            ((IntPart + option(lit<"."> + DecimalPart)) |
                             (lit<"."> + DecimalPart)))> {};
  struct PARTNUMBER : terminal<PartNumberBody> {};
  struct STEPNUMBER : terminal<PartNumberBody + lit<"."> + some(d)> {};

  struct ALPHA : terminal<cr<"A-Za-z">> {};

  // Native double quotes, plus the port's legacy single-quoted spelling.
  struct QSTRING : terminal<as<unquote>(through(lit<"\"">, lit<"\"">) |
                                        through(lit<"'">, lit<"'">))> {};
  struct FORM_LAYOUT : terminal<as<form_layout>(many(cr<R"( \t)">) + eol +
                                                some(cr<R"(^\r\n)">))> {};

  static constexpr auto BoolCompTok =
      as<ast::BoolCompOp::ne>(lit<"≠"> | lit<"!=">) |
      as<ast::BoolCompOp::le>(lit<"≤"> | lit<"<=">) |
      as<ast::BoolCompOp::ge>(lit<"≥"> | lit<"=>"> | lit<">=">) |
      as<ast::BoolCompOp::eq>(lit<"=">) | as<ast::BoolCompOp::lt>(lit<"<">) |
      as<ast::BoolCompOp::gt>(lit<">">);

  static constexpr auto BoolOpTok =
      as<ast::BoolOp::and_>(kw<"and">) | as<ast::BoolOp::or_>(kw<"or">);

  struct MathExpr;
  struct RangeCall;
  static constexpr auto UnaryFunction =
      as<ast::UnaryFn::sqrt_>(kw<"sqrt">) | as<ast::UnaryFn::log_>(kw<"log">) |
      as<ast::UnaryFn::exp_>(kw<"exp">) | as<ast::UnaryFn::sin_>(kw<"sin">) |
      as<ast::UnaryFn::cos_>(kw<"cos">) | as<ast::UnaryFn::ip_>(kw<"ip">) |
      as<ast::UnaryFn::fp_>(kw<"fp">) | as<ast::UnaryFn::dp_>(kw<"dp">) |
      as<ast::UnaryFn::xp_>(kw<"xp">) | as<ast::UnaryFn::sgn_>(kw<"sgn">);
  static constexpr auto UnaryArgument =
      assign<&ast::UnaryCall::arg>(ref<MathExpr>);
  static constexpr auto NaryFunction =
      as<ast::NaryFn::max_>(kw<"max">) | as<ast::NaryFn::min_>(kw<"min">) |
      as<ast::NaryFn::sum_>(kw<"sum">) | as<ast::NaryFn::prod_>(kw<"prod">);
  static constexpr auto NaryArguments =
      assign<&ast::NaryCall::first>(ref<MathExpr>) + lit<","> +
      some(append<&ast::NaryCall::rest>(ref<MathExpr>), lit<",">);

  struct Variable
      : rule<assign<&ast::Variable::name>(ref<ALPHA>) +
             option(lit<"("> + assign<&ast::Variable::index>(ref<MathExpr>) +
                    option(lit<","> +
                           assign<&ast::Variable::secondIndex>(ref<MathExpr>)) +
                    lit<")">)> {};

  struct PrimaryMath
      : rule<(lit<"("> + assign<&ast::GroupedMath::inner>(ref<MathExpr>) +
              lit<")">)  //
             | (lit<"["> + assign<&ast::GroupedMath::inner>(ref<MathExpr>) +
                lit<"]">)                                   //
             | assign<&ast::NumberLit::value>(ref<NUMBER>)  //
             | (lit<"|"> + assign<&ast::AbsoluteMath::inner>(ref<MathExpr>) +
                lit<"|">) |
             ref<Variable>  //
             | ref<RangeCall> |
             (assign<&ast::UnaryCall::fn>(UnaryFunction) +
              ((lit<"("> + UnaryArgument + lit<")">) |
               (lit<"["> + UnaryArgument + lit<"]">)))  //
             | (assign<&ast::NaryCall::fn>(NaryFunction) +
                ((lit<"("> + NaryArguments + lit<")">) |
                 (lit<"["> + NaryArguments + lit<"]">)))> {};

  struct MathExpr
      : infix<PrimaryMath, ast::BinMath,
              levels(left(as<ast::MathOp::power>(lit<"*">)),
                     left(as<ast::MathOp::mul>(lit<"·"> | lit<"•">) |
                          as<ast::MathOp::div>(lit<"/">)),
                     left(as<ast::MathOp::add>(lit<"+">) |
                          as<ast::MathOp::sub>(lit<"-">)))> {};

  struct Assignment
      : rule<assign<&ast::Assignment::target>(ref<Variable>) + lit<"="> +
             assign<&ast::Assignment::value>(ref<MathExpr>)> {};

  struct Comparison : rule<assign<&ast::Comparison::left>(ref<MathExpr>) +
                           assign<&ast::Comparison::op>(BoolCompTok) +
                           assign<&ast::Comparison::right>(ref<MathExpr>)> {};

  struct BoolExpr
      : rule<(lit<"("> + assign<&ast::GroupedBool::inner>(ref<BoolExpr>) +
              lit<")">)  //
             | (lit<"["> + assign<&ast::GroupedBool::inner>(ref<BoolExpr>) +
                lit<"]">)  //
             | (ref<Comparison> +
                option(nest<&ast::BoolChain::left>(
                    assign<&ast::BoolChain::op>(BoolOpTok) +
                    assign<&ast::BoolChain::right>(ref<BoolExpr>))))> {};

  struct RangeVal
      : rule<assign<&ast::RangeVal::start>(ref<MathExpr>) +
             option(lit<"("> + assign<&ast::RangeVal::step>(ref<MathExpr>) +
                    lit<")"> + assign<&ast::RangeVal::rest>(ref<RangeVal>))> {};

  struct IfCond : rule<kw<"if"> + assign<&ast::IfCond::cond>(ref<BoolExpr>)> {};
  static constexpr auto RangeBindingBody =
      assign<&ast::ForCond::var>(ref<Variable>) + lit<"="> +
      some(append<&ast::ForCond::values>(ref<RangeVal>), lit<",">);
  struct RangeBinding : rule<RangeBindingBody> {};
  struct RangeCall
      : rule<assign<&ast::RangeCall::fn>(NaryFunction) + lit<"["> +
             assign<&ast::RangeCall::range>(ref<RangeBinding>) + lit<":"> +
             assign<&ast::RangeCall::value>(ref<MathExpr>) + lit<"]">> {};
  struct ForCond : rule<kw<"for"> + RangeBindingBody> {};
  static constexpr auto ConditionalExpr = ref<IfCond> | ref<ForCond>;

  static constexpr auto StepSelExpr = create<ast::RefSelector>(
      assign<&ast::RefSelector::kind>(as<ast::SelKind::step_>(kw<"step">)) +
      assign<&ast::RefSelector::number>(ref<STEPNUMBER>));
  static constexpr auto PartSelExpr = create<ast::RefSelector>(
      assign<&ast::RefSelector::kind>(as<ast::SelKind::part_>(kw<"part">)) +
      assign<&ast::RefSelector::number>(ref<PARTNUMBER>));
  static constexpr auto FormSelExpr = create<ast::RefSelector>(
      assign<&ast::RefSelector::kind>(as<ast::SelKind::form_>(kw<"form">)) +
      assign<&ast::RefSelector::number>(ref<PARTNUMBER>));

  // toSel/doSel: no 'form', no 'all'.
  static constexpr auto RefSel2 = StepSelExpr | PartSelExpr;
  // delCmdSel/typeSel's step/part/form part.
  static constexpr auto RefSel3 = StepSelExpr | PartSelExpr | FormSelExpr;

  static constexpr auto AllSel3 = create<ast::AllSelector>(
      kw<"all"> + option(assign<&ast::AllSelector::restriction>(
                      as<ast::AllKind::steps_>(kw<"steps">) |
                      as<ast::AllKind::parts_>(kw<"parts">) |
                      as<ast::AllKind::forms_>(kw<"forms">))));
  static constexpr auto AllSel4 = create<ast::AllSelector>(
      kw<"all"> + option(assign<&ast::AllSelector::restriction>(
                      as<ast::AllKind::steps_>(kw<"steps">) |
                      as<ast::AllKind::parts_>(kw<"parts">) |
                      as<ast::AllKind::forms_>(kw<"forms">) |
                      as<ast::AllKind::values_>(kw<"values">))));

  struct GoCmd : rule<create<ast::GoCmd>(kw<"Go">)> {};
  struct CancelCmd : rule<create<ast::CancelCmd>(kw<"Cancel">)> {};
  struct DeleteCmdCmd : rule<kw<"Delete"> + assign<&ast::DeleteCmdCmd::target>(
                                                RefSel3 | AllSel3)> {};
  static constexpr auto DeleteSelector = RefSel3 | AllSel4;
  static constexpr auto DeleteListTarget = ref<Variable> | DeleteSelector;
  static constexpr auto DeleteListTail =
      many(lit<","> + append<&ast::DeleteListCmd::targets>(DeleteListTarget));
  struct DeleteListCmd
      : rule<kw<"Delete"> +
             ((append<&ast::DeleteListCmd::targets>(DeleteSelector) + lit<","> +
               append<&ast::DeleteListCmd::targets>(DeleteListTarget) +
               DeleteListTail) |
              (some(append<&ast::DeleteListCmd::targets>(ref<Variable>),
                    lit<",">) +
               lit<","> + append<&ast::DeleteListCmd::targets>(DeleteSelector) +
               DeleteListTail))> {};

  struct DoneCmd : rule<create<ast::DoneCmd>(kw<"Done">)> {};
  struct StopCmd : rule<create<ast::StopCmd>(kw<"Stop">)> {};
  struct DemandCmd
      : rule<kw<"Demand"> + assign<&ast::DemandCmd::var>(ref<Variable>) +
             option(kw<"as"> + assign<&ast::DemandCmd::prompt>(ref<QSTRING>))> {
  };
  struct ToCmd : rule<kw<"To"> + assign<&ast::ToCmd::target>(RefSel2)> {};

  struct SetCmd
      : rule<kw<"Set"> + assign<&ast::SetCmd::assignment>(ref<Assignment>)> {};
  struct LetCmd
      : rule<kw<"Let"> + assign<&ast::LetCmd::assignment>(ref<Assignment>)> {};
  struct DoCmd
      : rule<kw<"Do"> + assign<&ast::DoCmd::target>(RefSel2) +
             option(lit<","> + assign<&ast::DoCmd::times>(ref<MathExpr>) +
                    kw<"times">)> {};

  struct TypeContent
      : rule<(some(append<&ast::TypeFormContent::vars>(ref<MathExpr>),
                   lit<",">) +
              kw<"in"> + assign<&ast::TypeFormContent::form>(FormSelExpr))  //
             | some(append<&ast::TypeDataContent::items>(
                        ref<QSTRING> | ref<MathExpr> |
                        create<ast::TypeLineBreak>(lit<"_">)),
                    lit<",">)                                        //
             | assign<&ast::TypeSelContent::sel>(RefSel3 | AllSel4)  //
             | assign<&ast::TypeSysContent::kind>(
                   as<ast::TypeSysKind::size_>(kw<"size">) |
                   as<ast::TypeSysKind::time_>(kw<"time">) |
                   as<ast::TypeSysKind::users_>(kw<"users">))> {};
  struct TypeCmd
      : rule<kw<"Type"> + assign<&ast::TypeCmd::content>(ref<TypeContent>)> {};

  struct DeleteValCmd
      : rule<option(kw<"Delete">) +
             (some(append<&ast::DeleteValCmd::vars>(ref<Variable>),
                   lit<",">)  //
              | (kw<"all"> +
                 flag<&ast::DeleteValCmd::allValues>(kw<"values">)))> {};

  struct LineCmd : rule<create<ast::LineCmd>(kw<"Line">)> {};
  struct PageCmd : rule<create<ast::PageCmd>(kw<"Page">)> {};

  static constexpr auto ArbitraryCmd = ref<SetCmd> | ref<LetCmd> | ref<DoCmd> |
                                       ref<TypeCmd> | ref<DeleteValCmd> |
                                       ref<LineCmd> | ref<PageCmd>;
  static constexpr auto DirectCmd = ref<CancelCmd> | ref<DeleteListCmd> |
                                    ref<DeleteCmdCmd> | ref<GoCmd> |
                                    ArbitraryCmd;
  static constexpr auto IndirectCmd =
      ref<ToCmd> | ref<DoneCmd> | ref<StopCmd> | ref<DemandCmd> | ArbitraryCmd;
  struct DirectCommand
      : rule<DirectCmd + option(assign<&ast::Command::cond>(ConditionalExpr))> {
  };
  struct IndirectCommand
      : rule<IndirectCmd +
             option(assign<&ast::Command::cond>(ConditionalExpr))> {};

  struct DirectStmt
      : rule<assign<&ast::DirectStmt::command>(ref<DirectCommand>) + lit<".">> {
  };
  struct IndirectStmt
      : rule<assign<&ast::IndirectStmt::stepNumber>(ref<STEPNUMBER>) +
             assign<&ast::IndirectStmt::command>(ref<IndirectCommand>) +
             lit<".">> {};
  struct FormStmt
      : rule<kw<"Form"> + assign<&ast::FormStmt::partNumber>(ref<PARTNUMBER>) +
             lit<":"> +
             option(gap::none +
                    assign<&ast::FormStmt::layout>(ref<FORM_LAYOUT>))> {};
  struct AssignStmt
      : rule<assign<&ast::AssignStmt::assignment>(ref<Assignment>)> {};

  struct Statement : rule<ref<DirectStmt> | ref<IndirectStmt> | ref<FormStmt> |
                          ref<AssignStmt>> {};

  struct Program
      : rule<some(append<&ast::Program::statements>(ref<Statement>))> {};

  using entry = Program;
  using ignored = WS;
};

}  // namespace joss
