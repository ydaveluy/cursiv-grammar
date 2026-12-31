// The informix language: its grammar. Informix 4GL: a screen-oriented
// procedural language with embedded SQL. Keywords are case-insensitive;
// identifiers are ASCII letters, digits and underscore. EOL is trivia;
// semicolons terminate statements and retain PRINT newline suppression.
#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "informix/ast.hpp"

namespace informix {

inline constexpr auto unquote = [](std::string_view t) {
  t = t.substr(1, t.size() - 2);
  if (t.find('\\') == t.npos) return std::string(t);
  std::string out;
  out.reserve(t.size());
  for (std::size_t i = 0; i < t.size(); ++i) {
    if (t[i] == '\\' && i + 1 < t.size()) ++i;
    out += t[i];
  }
  return out;
};

struct Informix : cursiv::GrammarSpec {
  // ---------------------------------------------------------------- Lexer

  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct SEMIS : terminal<some(lit<";">)> {};
  struct SL_COMMENT : terminal<lit<"#"> + many(cr<R"(^\r\n)">)> {};
  struct SL_COMMENT2 : terminal<lit<"--", !cr<"@">> + many(cr<R"(^\r\n)">)> {};
  struct BLOCK_COMMENT : terminal<through(lit<"{">, lit<"}">)> {};
  struct CLASSIC_LINE : terminal<lit<"--@">> {};

  struct ID : terminal<cr<"A-Za-z_"> + many(cr<"A-Za-z_0-9">)> {};

  struct UINT : terminal<some(d)> {};
  struct NUMBER
      : terminal<as<double>(
            ((some(d) + option(lit<"."> + many(d))) | (lit<"."> + some(d))) +
            option(cr<"eE"> + option(cr<"+-">) + some(d)))> {};

  struct STRING_DQ
      : terminal<as<unquote>(
            lit<"\""> + many((lit<"\\"> + any) | cr<R"(^"\\)">) + lit<"\"">)> {
  };
  struct STRING_SQ
      : terminal<as<unquote>(
            lit<"'"> + many((lit<"\\"> + any) | cr<R"(^'\\)">) + lit<"'">)> {};

  // ----------------------------------------------------------- Soft words

  // constantIdentifier's keyword list, a name everywhere but where the
  // state reads it as the word itself. NOT and NULL are excluded: the
  // reference lists them too, but admitting them as plain names collides
  // with their use as operator/literal keywords through most of the
  // grammar for no realistic gain.
  static constexpr auto SoftKeyword =
      ikw<"ACCEPT", "ASCII", "COUNT", "CURRENT", "FALSE", "FIRST", "FOUND",
          "GROUP", "HIDE", "INDEX", "INT_FLAG", "INTERRUPT", "LAST", "LENGTH",
          "LINENO", "MDY", "NO", "NOTFOUND", "PAGENO", "REAL", "SIZE", "SQL",
          "STATUS", "TEMP", "TIME", "TODAY", "TRUE", "USER", "WAIT", "WEEKDAY",
          "WORK">;
  static constexpr auto Name = ref<ID> | SoftKeyword;

  // functionIdentifier's own keyword set, beyond SoftKeyword.
  static constexpr auto FuncKeyword =
      ikw<"DAY", "YEAR", "MONTH", "EXTEND", "INFIELD", "PREPARE", "DECODE",
          "NVL", "COLUMN", "SUM", "AVG", "MIN", "MAX", "MOD", "DATE", "ORD">;
  static constexpr auto FuncName = Name | FuncKeyword;

  // -------------------------------------------------------------- Operators

  struct OP_NE : terminal<as<ast::Op::ne>(lit<"<>"> | lit<"!="> | lit<"^=">)> {
  };

  static constexpr auto OpMul = as<ast::Op::multiply>(lit<"*">) |
                                as<ast::Op::divide>(lit<"/">) |
                                as<ast::Op::int_div>(ikw<"DIV">);
  static constexpr auto OpAdd =
      as<ast::Op::add>(lit<"+">) | as<ast::Op::subtract>(lit<"-">);
  static constexpr auto OpConcat = as<ast::Op::concat>(lit<"||">);
  static constexpr auto OpCompare =
      ref<OP_NE> | as<ast::Op::le>(lit<"<=">) | as<ast::Op::ge>(lit<">=">) |
      as<ast::Op::eq>(lit<"=="> | lit<"=">) | as<ast::Op::lt>(lit<"<">) |
      as<ast::Op::gt>(lit<">">);
  static constexpr auto OpAnd = as<ast::Op::logical_and>(ikw<"AND">);
  static constexpr auto OpOr = as<ast::Op::logical_or>(ikw<"OR">);

  struct CmpGe : rule<as<ast::CompareOp::ge>(lit<">=">)> {};
  struct CmpGt : rule<as<ast::CompareOp::gt>(lit<">">)> {};

  // ------------------------------------------------------------------ Expr

  struct Expression;
  struct LikeExpression;
  struct FuncCall;
  struct TemporalExprR;
  struct SelectStmt;
  struct UnionArm;
  struct FromItem;
  struct Statement;

  struct NullLitR : rule<create<ast::NullLit> + ikw<"NULL">> {};
  struct BoolLitR
      : rule<create<ast::BoolLit> +
             (flag<&ast::BoolLit::value>(ikw<"TRUE">) | ikw<"FALSE">)> {};
  struct NumberLitR : rule<assign<&ast::NumberLit::value>(ref<NUMBER>)> {};
  struct StringLitR
      : rule<assign<&ast::StringLit::value>(ref<STRING_DQ> | ref<STRING_SQ>)> {
  };
  struct StarExprR : rule<create<ast::StarExpr> + lit<"*">> {};

  // A signed numeric literal: array/type sizes, `HELP`/margin numbers.
  struct SignedNumber
      : rule<option(flag<&ast::NumberLit::negative>(lit<"-">) | lit<"+">) +
             assign<&ast::NumberLit::value>(ref<NUMBER>)> {};
  static constexpr auto SignedNumberText =
      option(lit<"-"> | lit<"+">) + ref<NUMBER>;

  struct Primary : rule<assign<&ast::NameRef::name>(Name)> {};

  struct ComponentRef
      : rule<ref<Primary> +
             many(nest<&ast::IndexExpr::base>(
                      lit<"["> +
                      some(append<&ast::IndexExpr::indices>(ref<Expression>),
                           lit<",">) +
                      lit<"]">) |
                  nest<&ast::AllFieldsRef::base>(lit<"."> + lit<"*">) |
                  nest<&ast::NameRef::base>(
                      lit<"."> + assign<&ast::NameRef::name>(Name))) +
             option(nest<&ast::FieldRange::from>(
                 ikw<"THROUGH", "THRU"> +
                 option(flag<&ast::FieldRange::same>(ikw<"SAME"> + lit<".">)) +
                 assign<&ast::FieldRange::to>(ref<ComponentRef>)))> {};

  static constexpr auto FuncArgs =
      lit<"("> +
      option(flag<&ast::FuncCall::star>(lit<"*">) |
             (option(flag<&ast::FuncCall::distinct>(ikw<"DISTINCT">) |
                     flag<&ast::FuncCall::all>(ikw<"ALL">)) +
              some(append<&ast::FuncCall::args>(ref<Expression>), lit<",">))) +
      lit<")">;

  // FuncKeyword's own keywords never denote a plain name, so their call
  // parens stay optional. The Name-overlapping keywords (COUNT, LENGTH,
  // TIME, TODAY, ...) keep parens mandatory: bare, they already parse as a
  // name, and optional parens there would make every occurrence ambiguous
  // between a call and a name.
  struct FuncCall
      : rule<option(flag<&ast::FuncCall::group>(ikw<"GROUP">)) +
             ((assign<&ast::FuncCall::name>(FuncKeyword) + option(FuncArgs)) |
              (assign<&ast::FuncCall::name>(Name) + FuncArgs))> {};

  struct SubqueryExprR
      : rule<lit<"("> + assign<&ast::SubqueryExpr::select>(ref<SelectStmt>) +
             lit<")">> {};

  // sqlFactor2's row-value form: `(a, b, ...)`, two or more items -- one
  // item alone is the plain grouping alternative below instead.
  struct TupleExprR
      : rule<create<ast::TupleExpr>(
            lit<"("> + append<&ast::TupleExpr::items>(ref<Expression>) +
            some(lit<","> + append<&ast::TupleExpr::items>(ref<Expression>)) +
            lit<")">)> {};

  struct Atom : rule<(lit<"("> + ref<Expression> + lit<")">)  //
                     | ref<NullLitR>                          //
                     | ref<BoolLitR>                          //
                     | ref<NumberLitR>                        //
                     | ref<StringLitR>                        //
                     | ref<StarExprR>                         //
                     | ref<TemporalExprR>                     //
                     | ref<FuncCall>                          //
                     | ref<SubqueryExprR>                     //
                     | ref<TupleExprR>                        //
                     | ref<ComponentRef>> {};

  static constexpr auto AnyUnit = as<ast::TimeUnit::year>(ikw<"YEAR">) |
                                  as<ast::TimeUnit::month>(ikw<"MONTH">) |
                                  as<ast::TimeUnit::day>(ikw<"DAY">) |
                                  as<ast::TimeUnit::hour>(ikw<"HOUR">) |
                                  as<ast::TimeUnit::minute>(ikw<"MINUTE">) |
                                  as<ast::TimeUnit::second>(ikw<"SECOND">) |
                                  as<ast::TimeUnit::fraction>(ikw<"FRACTION">);

  template <class T>
  static constexpr auto FromUnit =
      assign<&T::from>(AnyUnit) +
      option(lit<"("> + assign<&T::fromPrecision>(ref<UINT>) + lit<")">);
  template <class T>
  static constexpr auto ToUnit =
      assign<&T::to>(AnyUnit) +
      option(lit<"("> + assign<&T::toPrecision>(ref<UINT>) + lit<")">);
  static constexpr auto TemporalChar = cr<R"(0-9:.+ \t\r\n-)">;
  struct TEMPORAL_BODY : terminal<lit<"("> + many(TemporalChar) + d +
                                  many(TemporalChar) + lit<")">> {};
  struct TemporalExprR
      : rule<create<ast::TemporalExpr>(
            ((assign<&ast::TemporalExpr::kind>(
                  as<ast::TemporalKind::datetime_literal>(ikw<"DATETIME">) |
                  as<ast::TemporalKind::interval_literal>(ikw<"INTERVAL">)) +
              assign<&ast::TemporalExpr::payload>(ref<TEMPORAL_BODY>) +
              FromUnit<ast::TemporalExpr> + ikw<"TO"> +
              ToUnit<ast::TemporalExpr>) |
             (assign<&ast::TemporalExpr::kind>(
                  as<ast::TemporalKind::current>(ikw<"CURRENT">)) +
              option(FromUnit<ast::TemporalExpr> + ikw<"TO"> +
                     ToUnit<ast::TemporalExpr>))))> {};

  struct UnitsAtom
      : rule<ref<Atom> +
             option(nest<&ast::UnitsExpr::operand>(
                 ikw<"UNITS"> + assign<&ast::UnitsExpr::unit>(AnyUnit)))> {};

  struct ExistsExprR
      : rule<option(flag<&ast::ExistsExpr::negated>(ikw<"NOT">)) +
             ikw<"EXISTS"> + lit<"("> +
             assign<&ast::ExistsExpr::subquery>(ref<SelectStmt>) + lit<")">> {};

  struct QuantifiedExprR
      : rule<assign<&ast::QuantifiedExpr::left>(ref<LikeExpression>) +
             assign<&ast::QuantifiedExpr::op>(
                 as<ast::CompareOp::ne>(ref<OP_NE>) |
                 as<ast::CompareOp::le>(lit<"<=">) | ref<CmpGe> |
                 as<ast::CompareOp::eq>(lit<"=="> | lit<"=">) |
                 as<ast::CompareOp::lt>(lit<"<">) | ref<CmpGt>) +
             option(flag<&ast::QuantifiedExpr::all>(ikw<"ALL">) |
                    flag<&ast::QuantifiedExpr::any>(ikw<"ANY">) |
                    flag<&ast::QuantifiedExpr::some>(ikw<"SOME">)) +
             lit<"("> +
             assign<&ast::QuantifiedExpr::subquery>(ref<SelectStmt>) +
             lit<")">> {};

  static constexpr auto OpPower =
      as<ast::Op::power>(lit<"**">) | as<ast::Op::mod>(ikw<"MOD">);
  // Sign, `**` and `MOD`, `*` `/` `DIV`, `+` `-`, `||`, tightest first.
  struct ArithConcat
      : infix<UnitsAtom, ast::BinaryExpr,
              levels(prefix<ast::UnaryExpr>(lit<"-"> | lit<"+">), left(OpPower),
                     left(OpMul), left(OpAdd), left(OpConcat))> {};

  struct LikeExpression
      : rule<ref<ArithConcat> +
             option(nest<&ast::LikeExpr::operand>(
                 option(flag<&ast::LikeExpr::negated>(ikw<"NOT">)) +
                 (ikw<"LIKE"> | flag<&ast::LikeExpr::matches>(ikw<"MATCHES">)) +
                 assign<&ast::LikeExpr::pattern>(ref<LikeExpression>) +
                 option(ikw<"ESCAPE"> +
                        assign<&ast::LikeExpr::escape>(ref<StringLitR>))))> {};

  struct ComparisonBase
      : rule<ref<QuantifiedExprR> | ref<ExistsExprR> | ref<LikeExpression>> {};
  struct Comparison : infix<ComparisonBase, ast::BinaryExpr, left(OpCompare)> {
  };
  struct Membership
      : rule<ref<Comparison> +
             option(nest<&ast::InExpr::operand>(
                 option(flag<&ast::InExpr::negated>(ikw<"NOT">)) + ikw<"IN"> +
                 lit<"("> +
                 (assign<&ast::InExpr::subquery>(ref<SelectStmt>) |
                  some(append<&ast::InExpr::values>(ref<Expression>),
                       lit<",">)) +
                 lit<")">))> {};
  struct BetweenExpression
      : rule<ref<Membership> +
             many(nest<&ast::BetweenExpr::operand>(
                 option(flag<&ast::BetweenExpr::negated>(ikw<"NOT">)) +
                 ikw<"BETWEEN"> +
                 assign<&ast::BetweenExpr::low>(ref<Membership>) + ikw<"AND"> +
                 assign<&ast::BetweenExpr::high>(ref<Membership>)))> {};
  struct Postfix
      : rule<ref<BetweenExpression> +
             many(nest<&ast::IsNullExpr::operand>(
                 ikw<"IS"> +
                 option(flag<&ast::IsNullExpr::negated>(ikw<"NOT">)) +
                 ikw<"NULL">))> {};
  struct LogicalNot
      : rule<ref<Postfix> |
             (assign<&ast::UnaryExpr::op>(ikw<"NOT">) +
              assign<&ast::UnaryExpr::operand>(ref<LogicalNot>))> {};
  struct LogicalExpression
      : infix<LogicalNot, ast::BinaryExpr, levels(left(OpAnd), left(OpOr))> {};

  static constexpr auto LineNumber = ref<SignedNumber> | ref<ComponentRef>;
  static constexpr auto PrefixFormat =
      (as<ast::FormatOperator::ascii>(ikw<"ASCII">) |
       as<ast::FormatOperator::column>(ikw<"COLUMN">) |
       as<ast::FormatOperator::ord>(ikw<"ORD">)) +
      !lit<"(">;
  struct Expression
      : rule<(assign<&ast::FormatExpr::op>(PrefixFormat) +
              assign<&ast::FormatExpr::operand>(ref<Expression>)) |
             (ref<LogicalExpression> +
              many(nest<&ast::FormatExpr::operand>(
                  assign<&ast::FormatExpr::op>(
                      as<ast::FormatOperator::clipped>(ikw<"CLIPPED">) |
                      as<ast::FormatOperator::spaces>(ikw<"SPACE", "SPACES">)) |
                  (assign<&ast::FormatExpr::op>(
                       as<ast::FormatOperator::wordwrap>(ikw<"WORDWRAP">)) +
                   option(ikw<"RIGHT"> + ikw<"MARGIN"> +
                          assign<&ast::FormatExpr::rightMargin>(LineNumber))) |
                  (assign<&ast::FormatExpr::op>(
                       as<ast::FormatOperator::using_>(ikw<"USING">)) +
                   assign<&ast::FormatExpr::format>(ref<Expression>)))))> {};

  static constexpr auto ActualParam = ref<StarExprR> | ref<Expression>;

  // ------------------------------------------------------------------ Types

  struct TypeSpec;
  struct VarGroup;

  static constexpr auto SizeParen =
      lit<"("> + assign<&ast::ScalarType::size1>(ref<UINT>) +
      option(lit<","> + assign<&ast::ScalarType::size2>(ref<UINT>)) + lit<")">;

  struct CharType
      : rule<(assign<&ast::ScalarType::keyword>(ikw<"VARCHAR", "NVARCHAR">) +
              SizeParen) |
             (assign<&ast::ScalarType::keyword>(
                  ikw<"CHAR", "NCHAR", "CHARACTER">) +
              option(lit<"("> + assign<&ast::ScalarType::size1>(ref<UINT>) +
                     lit<")">))> {};

  struct NumberType
      : rule<assign<&ast::ScalarType::keyword>(
                 ikw<"BIGINT", "INTEGER", "INT", "SMALLINT", "SMALLFLOAT",
                     "REAL">) |
             (assign<&ast::ScalarType::keyword>(
                  ikw<"DECIMAL", "DEC", "NUMERIC", "MONEY">) +
              option(SizeParen)) |
             (assign<&ast::ScalarType::keyword>(ikw<"FLOAT", "DOUBLE">) +
              option(lit<"("> + assign<&ast::ScalarType::size1>(ref<UINT>) +
                     lit<")">))> {};

  static constexpr auto FromUnitExpr = FromUnit<ast::DateTimeType>;
  static constexpr auto ToUnitExpr = ToUnit<ast::DateTimeType>;

  struct TimeType
      : rule<flag<&ast::DateTimeType::isDate>(ikw<"DATE">) |
             create<ast::DateTimeType>(ikw<"DATETIME"> + FromUnitExpr +
                                       ikw<"TO"> + ToUnitExpr) |
             create<ast::DateTimeType>(
                 flag<&ast::DateTimeType::isInterval>(ikw<"INTERVAL">) +
                 FromUnitExpr + ikw<"TO"> + ToUnitExpr)> {};

  struct LargeType
      : rule<assign<&ast::ScalarType::keyword>(ikw<"TEXT", "BYTE">)> {};

  struct QualifiedTypeName : rule<Name + many(lit<"."> + Name)> {};
  struct IndirectType
      : rule<ikw<"LIKE"> +
             assign<&ast::LikeType::table>(ref<QualifiedTypeName>) + lit<"."> +
             assign<&ast::LikeType::column>(Name)> {};

  struct ArrayDimsR
      : rule<lit<"["> +
             some(append<&ast::ArrayDims::sizes>(ref<UINT>), lit<",">) +
             lit<"]">> {};

  struct RecordType
      : rule<ikw<"RECORD"> + ikw<"LIKE"> +
             assign<&ast::RecordType::likeTable>(ref<QualifiedTypeName>) +
             lit<"."> + lit<"*">> {};

  struct RecordTypeBody
      : rule<ikw<"RECORD"> +
             some(append<&ast::RecordType::fields>(ref<VarGroup>), lit<",">) +
             ikw<"END"> + ikw<"RECORD">> {};

  struct ArrayTypeR
      : rule<ikw<"ARRAY"> + assign<&ast::ArrayType::dims>(ref<ArrayDimsR>) +
             ikw<"OF"> + assign<&ast::ArrayType::element>(ref<TypeSpec>)> {};

  struct DynArrayTypeR
      : rule<ikw<"DYNAMIC"> + ikw<"ARRAY"> + ikw<"WITH"> +
             assign<&ast::DynArrayType::dimensions>(ref<UINT>) +
             ikw<"DIMENSIONS"> + ikw<"OF"> +
             assign<&ast::DynArrayType::element>(ref<TypeSpec>)> {};

  struct TypeSpec : rule<ref<CharType>          //
                         | ref<NumberType>      //
                         | ref<TimeType>        //
                         | ref<IndirectType>    //
                         | ref<LargeType>       //
                         | ref<RecordType>      //
                         | ref<RecordTypeBody>  //
                         | ref<ArrayTypeR>      //
                         | ref<DynArrayTypeR>> {};

  struct VarGroup : rule<some(append<&ast::VarGroup::names>(Name), lit<",">) +
                         assign<&ast::VarGroup::type>(ref<TypeSpec>)> {};

  struct TypeDeclR
      : rule<ikw<"DEFINE"> +
             some(append<&ast::TypeDecl::groups>(ref<VarGroup>), lit<",">) +
             many(ref<SEMIS>)> {};

  // -------------------------------------------------------------- Statement

  struct LetStmtR
      : rule<ikw<"LET"> + assign<&ast::LetStmt::target>(ref<ComponentRef>) +
             lit<"="> +
             some(append<&ast::LetStmt::values>(ref<Expression>), lit<",">)> {};

  struct CallStmtR
      : rule<ikw<"CALL"> + assign<&ast::CallStmt::name>(FuncName) + lit<"("> +
             many(append<&ast::CallStmt::args>(ActualParam), lit<",">) +
             lit<")"> +
             option(ikw<"RETURNING"> +
                    some(append<&ast::CallStmt::returning>(ref<ComponentRef>),
                         lit<",">))> {};

  struct RunStmtR
      : rule<ikw<"RUN"> +
             assign<&ast::RunStmt::command>(ref<ComponentRef> |
                                            ref<StringLitR>) +
             option(flag<&ast::RunStmt::formMode>(ikw<"IN"> + ikw<"FORM"> +
                                                  ikw<"MODE">) |
                    flag<&ast::RunStmt::lineMode>(ikw<"IN"> + ikw<"LINE"> +
                                                  ikw<"MODE">)) +
             option(flag<&ast::RunStmt::withoutWaiting>(ikw<"WITHOUT"> +
                                                        ikw<"WAITING">) |
                    (ikw<"RETURNING"> +
                     assign<&ast::RunStmt::returningVar>(ref<ComponentRef>)))> {
  };

  struct GotoStmtR : rule<ikw<"GOTO"> + option(lit<":">) +
                          assign<&ast::GotoStmt::label>(Name)> {};

  struct SleepStmtR
      : rule<ikw<"SLEEP"> + assign<&ast::SleepStmt::seconds>(ref<Expression>)> {
  };

  static constexpr auto BlockKindWord =
      as<ast::BlockKind::foreach_>(ikw<"FOREACH">) |
      as<ast::BlockKind::for_>(ikw<"FOR">) |
      as<ast::BlockKind::case_>(ikw<"CASE">) |
      as<ast::BlockKind::construct>(ikw<"CONSTRUCT">) |
      as<ast::BlockKind::display>(ikw<"DISPLAY">) |
      as<ast::BlockKind::input>(ikw<"INPUT">) |
      as<ast::BlockKind::menu>(ikw<"MENU">) |
      as<ast::BlockKind::report>(ikw<"REPORT">) |
      as<ast::BlockKind::while_>(ikw<"WHILE">);

  struct ExitStmtR
      : rule<(ikw<"EXIT"> + assign<&ast::ExitStmt::kind>(BlockKindWord)) |
             (ikw<"EXIT"> +
              assign<&ast::ExitStmt::kind>(
                  as<ast::BlockKind::program>(ikw<"PROGRAM">)) +
              option((lit<"("> +
                      assign<&ast::ExitStmt::programCode>(ref<Expression>) +
                      lit<")">) |
                     assign<&ast::ExitStmt::programCode>(ref<Expression>)))> {};

  struct ContinueStmtR : rule<ikw<"CONTINUE"> +
                              assign<&ast::ContinueStmt::kind>(BlockKindWord)> {
  };

  struct ReturnStmtR
      : rule<ikw<"RETURN"> +
             many(append<&ast::ReturnStmt::values>(ref<Expression>),
                  lit<",">)> {};

  struct DeferStmtR : rule<ikw<"DEFER"> +
                           (flag<&ast::DeferStmt::interrupt>(ikw<"INTERRUPT">) |
                            ikw<"QUIT">)> {};

  struct IfStmtR
      : rule<ikw<"IF"> + assign<&ast::IfStmt::cond>(ref<Expression>) +
             ikw<"THEN"> +
             many(append<&ast::IfStmt::thenBody>(ref<Statement>)) +
             option(ikw<"ELSE"> +
                    many(append<&ast::IfStmt::elseBody>(ref<Statement>))) +
             ikw<"END"> + ikw<"IF">> {};

  struct CaseWhenR
      : rule<ikw<"WHEN"> + assign<&ast::CaseWhen::test>(ref<Expression>) +
             many(append<&ast::CaseWhen::body>(ref<Statement>))> {};

  struct CaseStmtR
      : rule<(ikw<"CASE"> + assign<&ast::CaseStmt::subject>(ref<Expression>) +
              many(append<&ast::CaseStmt::whens>(ref<CaseWhenR>)) +
              option(ikw<"OTHERWISE"> +
                     many(append<&ast::CaseStmt::otherwise>(ref<Statement>))) +
              ikw<"END"> + ikw<"CASE">) |
             (ikw<"CASE"> +
              many(append<&ast::CaseStmt::whens>(ref<CaseWhenR>)) +
              option(ikw<"OTHERWISE"> +
                     many(append<&ast::CaseStmt::otherwise>(ref<Statement>))) +
              ikw<"END"> + ikw<"CASE">)> {};

  struct WhileStmtR
      : rule<ikw<"WHILE"> + assign<&ast::WhileStmt::cond>(ref<Expression>) +
             many(append<&ast::WhileStmt::body>(ref<Statement>)) + ikw<"END"> +
             ikw<"WHILE">> {};

  struct ForStmtR
      : rule<ikw<"FOR"> + assign<&ast::ForStmt::var>(Name) + lit<"="> +
             assign<&ast::ForStmt::from>(ref<Expression>) + ikw<"TO"> +
             assign<&ast::ForStmt::to>(ref<Expression>) +
             option(ikw<"STEP"> +
                    assign<&ast::ForStmt::step>(ref<Expression>)) +
             many(append<&ast::ForStmt::body>(ref<Statement>)) + ikw<"END"> +
             ikw<"FOR">> {};

  struct ForEachStmtR
      : rule<ikw<"FOREACH"> + assign<&ast::ForEachStmt::cursorName>(Name) +
             option(ikw<"USING"> + some(append<&ast::ForEachStmt::usingVars>(
                                            ref<ComponentRef>),
                                        lit<",">)) +
             option(ikw<"INTO"> +
                    some(append<&ast::ForEachStmt::intoVars>(ref<ComponentRef>),
                         lit<",">)) +
             option(flag<&ast::ForEachStmt::reoptimization>(
                 ikw<"WITH"> + ikw<"REOPTIMIZATION">)) +
             many(append<&ast::ForEachStmt::body>(ref<Statement>)) +
             ikw<"END"> + ikw<"FOREACH">> {};

  // ------------------------------------------------------------ Storage

  struct AllocateArrayStmtR
      : rule<ikw<"ALLOCATE"> + ikw<"ARRAY"> +
             assign<&ast::AllocateArrayStmt::name>(Name) +
             assign<&ast::AllocateArrayStmt::dims>(ref<ArrayDimsR>)> {};

  struct DeallocateArrayStmtR
      : rule<ikw<"DEALLOCATE"> + ikw<"ARRAY"> +
             assign<&ast::DeallocateArrayStmt::name>(Name)> {};

  struct ResizeArrayStmtR
      : rule<ikw<"RESIZE"> + ikw<"ARRAY"> +
             assign<&ast::ResizeArrayStmt::name>(Name) +
             assign<&ast::ResizeArrayStmt::dims>(ref<ArrayDimsR>)> {};

  struct LocateStmtR
      : rule<ikw<"LOCATE"> +
             some(append<&ast::LocateStmt::vars>(ref<ComponentRef>), lit<",">) +
             ikw<"IN"> +
             (flag<&ast::LocateStmt::inMemory>(ikw<"MEMORY">) |
              (ikw<"FILE"> + option(assign<&ast::LocateStmt::file>(
                                 ref<ComponentRef> | ref<StringLitR>))))> {};

  struct FreeVariablesStmtR
      : rule<ikw<"FREE"> +
             some(append<&ast::FreeVariablesStmt::vars>(ref<ComponentRef>),
                  lit<",">)> {};

  struct InitializeStmtR
      : rule<ikw<"INITIALIZE"> +
             some(append<&ast::InitializeStmt::vars>(ref<ComponentRef>),
                  lit<",">) +
             (flag<&ast::InitializeStmt::toNull>(ikw<"TO"> + ikw<"NULL">) |
              (ikw<"LIKE"> +
               some(append<&ast::InitializeStmt::likeExprs>(ref<Expression>),
                    lit<",">)))> {};

  struct ValidateStmtR
      : rule<ikw<"VALIDATE"> +
             some(append<&ast::ValidateStmt::vars>(ref<ComponentRef>),
                  lit<",">) +
             ikw<"LIKE"> +
             some(append<&ast::ValidateStmt::likeExprs>(ref<Expression>),
                  lit<",">)> {};

  // ------------------------------------------------------ Attributes/UI

  static constexpr auto AttributeName =
      ikw<"BLACK", "BLUE", "CYAN", "GREEN", "MAGENTA", "RED", "WHITE", "YELLOW",
          "BOLD", "DIM", "NORMAL", "INVISIBLE", "REVERSE", "BLINK",
          "UNDERLINE">;

  struct AttributeListR
      : rule<ikw<"ATTRIBUTE", "ATTRIBUTES"> + lit<"("> +
             some(append<&ast::AttributeList::names>(AttributeName), lit<",">) +
             lit<")">> {};

  struct KeyEventR
      : rule<ikw<"ON"> + ikw<"KEY"> + lit<"("> +
             some(append<&ast::KeyEvent::keys>(ref<Expression>), lit<",">) +
             lit<")"> + many(append<&ast::KeyEvent::body>(ref<Statement>))> {};

  struct DisplayStmtR
      : rule<ikw<"DISPLAY"> +
             ((flag<&ast::DisplayStmt::byName>(ikw<"BY"> + ikw<"NAME">) +
               some(append<&ast::DisplayStmt::items>(ref<Expression>),
                    lit<",">)) |
              (some(append<&ast::DisplayStmt::items>(ref<Expression>),
                    lit<",">) +
               option((ikw<"TO"> + some(append<&ast::DisplayStmt::toFields>(
                                            ref<ComponentRef>),
                                        lit<",">)) |
                      (ikw<"AT"> +
                       assign<&ast::DisplayStmt::atRow>(ref<Expression>) +
                       lit<","> +
                       assign<&ast::DisplayStmt::atCol>(ref<Expression>))))) +
             option(
                 assign<&ast::DisplayStmt::attributes>(ref<AttributeListR>))> {
  };

  struct DisplayArrayStmtR
      : rule<ikw<"DISPLAY"> + ikw<"ARRAY"> +
             assign<&ast::DisplayArrayStmt::array>(ref<Expression>) +
             ikw<"TO"> + assign<&ast::DisplayArrayStmt::to>(ref<Expression>) +
             option(assign<&ast::DisplayArrayStmt::attributes>(
                 ref<AttributeListR>)) +
             many(append<&ast::DisplayArrayStmt::events>(ref<KeyEventR>)) +
             option(ikw<"END"> + ikw<"DISPLAY">)> {};

  struct FieldEventMoment
      : rule<assign<&ast::FieldEvent::kind>(
                 as<ast::FieldEventKind::beforeInput>(ikw<"BEFORE"> +
                                                      ikw<"INPUT">) |
                 as<ast::FieldEventKind::afterInput>(ikw<"AFTER"> +
                                                     ikw<"INPUT">) |
                 as<ast::FieldEventKind::beforeRow>(ikw<"BEFORE"> +
                                                    ikw<"ROW">) |
                 as<ast::FieldEventKind::afterRow>(ikw<"AFTER"> + ikw<"ROW">) |
                 as<ast::FieldEventKind::beforeInsert>(ikw<"BEFORE"> +
                                                       ikw<"INSERT">) |
                 as<ast::FieldEventKind::afterInsert>(ikw<"AFTER"> +
                                                      ikw<"INSERT">) |
                 as<ast::FieldEventKind::beforeDelete>(ikw<"BEFORE"> +
                                                       ikw<"DELETE">) |
                 as<ast::FieldEventKind::afterDelete>(ikw<"AFTER"> +
                                                      ikw<"DELETE">)) +
             many(append<&ast::FieldEvent::body>(ref<Statement>))> {};

  struct FieldEventConstructMoment
      : rule<assign<&ast::FieldEvent::kind>(
                 as<ast::FieldEventKind::beforeConstruct>(ikw<"BEFORE"> +
                                                          ikw<"CONSTRUCT">) |
                 as<ast::FieldEventKind::afterConstruct>(ikw<"AFTER"> +
                                                         ikw<"CONSTRUCT">)) +
             many(append<&ast::FieldEvent::body>(ref<Statement>))> {};

  struct FieldEventField
      : rule<assign<&ast::FieldEvent::kind>(
                 as<ast::FieldEventKind::beforeField>(ikw<"BEFORE"> +
                                                      ikw<"FIELD">) |
                 as<ast::FieldEventKind::afterField>(ikw<"AFTER"> +
                                                     ikw<"FIELD">)) +
             some(append<&ast::FieldEvent::fields>(ref<Expression>), lit<",">) +
             many(append<&ast::FieldEvent::body>(ref<Statement>))> {};

  struct FieldEventKey
      : rule<assign<&ast::FieldEvent::kind>(
                 as<ast::FieldEventKind::onKey>(ikw<"ON"> + ikw<"KEY">)) +
             lit<"("> +
             some(append<&ast::FieldEvent::keys>(ref<Expression>), lit<",">) +
             lit<")"> + many(append<&ast::FieldEvent::body>(ref<Statement>))> {
  };

  static constexpr auto InputEventR =
      ref<FieldEventField> | ref<FieldEventMoment> | ref<FieldEventKey>;
  static constexpr auto ConstructEventR = ref<FieldEventField> |
                                          ref<FieldEventConstructMoment> |
                                          ref<FieldEventKey>;

  struct InputStmtR
      : rule<ikw<"INPUT"> +
             ((flag<&ast::InputStmt::byName>(ikw<"BY"> + ikw<"NAME">) +
               some(append<&ast::InputStmt::items>(ref<Expression>), lit<",">) +
               option(flag<&ast::InputStmt::withoutDefaults>(
                   ikw<"WITHOUT"> + ikw<"DEFAULTS">))) |
              (some(append<&ast::InputStmt::items>(ref<Expression>), lit<",">) +
               option(flag<&ast::InputStmt::withoutDefaults>(ikw<"WITHOUT"> +
                                                             ikw<"DEFAULTS">)) +
               ikw<"FROM"> +
               some(append<&ast::InputStmt::fromFields>(ref<ComponentRef>),
                    lit<",">))) +
             option(assign<&ast::InputStmt::attributes>(ref<AttributeListR>)) +
             option(ikw<"HELP"> +
                    assign<&ast::InputStmt::help>(ref<SignedNumber>)) +
             option(some(append<&ast::InputStmt::events>(InputEventR)) +
                    ikw<"END"> + ikw<"INPUT">)> {};

  struct InputArrayStmtR
      : rule<ikw<"INPUT"> + ikw<"ARRAY"> +
             assign<&ast::InputArrayStmt::array>(ref<Expression>) +
             option(flag<&ast::InputArrayStmt::withoutDefaults>(
                 ikw<"WITHOUT"> + ikw<"DEFAULTS">)) +
             ikw<"FROM"> +
             some(append<&ast::InputArrayStmt::from>(ref<Expression>),
                  lit<",">) +
             option(ikw<"HELP"> +
                    assign<&ast::InputArrayStmt::help>(ref<SignedNumber>)) +
             option(assign<&ast::InputArrayStmt::attributes>(
                 ref<AttributeListR>)) +
             option(some(append<&ast::InputArrayStmt::events>(InputEventR)) +
                    ikw<"END"> + ikw<"INPUT">)> {};

  struct NextFieldStmtR
      : rule<ikw<"NEXT"> + ikw<"FIELD"> +
             (flag<&ast::NextFieldStmt::next>(ikw<"NEXT">) |
              flag<&ast::NextFieldStmt::previous>(ikw<"PREVIOUS">) |
              assign<&ast::NextFieldStmt::field>(ref<ComponentRef>))> {};

  struct ConstructStmtR
      : rule<ikw<"CONSTRUCT"> +
             ((flag<&ast::ConstructStmt::byName>(ikw<"BY"> + ikw<"NAME">) +
               assign<&ast::ConstructStmt::target>(ref<ComponentRef>) +
               ikw<"ON"> +
               some(append<&ast::ConstructStmt::columns>(ref<ComponentRef>),
                    lit<",">)) |
              (assign<&ast::ConstructStmt::target>(ref<ComponentRef>) +
               ikw<"ON"> +
               some(append<&ast::ConstructStmt::columns>(ref<ComponentRef>),
                    lit<",">) +
               ikw<"FROM"> +
               some(append<&ast::ConstructStmt::fromFields>(ref<Expression>),
                    lit<",">))) +
             option(
                 assign<&ast::ConstructStmt::attributes>(ref<AttributeListR>)) +
             option(ikw<"HELP"> +
                    assign<&ast::ConstructStmt::help>(ref<SignedNumber>)) +
             option(some(append<&ast::ConstructStmt::events>(ConstructEventR)) +
                    ikw<"END"> + ikw<"CONSTRUCT">)> {};

  struct MenuEventBefore
      : rule<flag<&ast::MenuEvent::beforeMenu>(ikw<"BEFORE"> + ikw<"MENU">) +
             many(append<&ast::MenuEvent::body>(ref<Statement>))> {};

  static constexpr auto MenuOptionText =
      assign<&ast::MenuEvent::optionName>(ref<Expression>) +
      option(assign<&ast::MenuEvent::description>(ref<Expression>)) +
      option(ikw<"HELP"> + assign<&ast::MenuEvent::help>(ref<SignedNumber>));
  struct MenuEventCommand
      : rule<ikw<"COMMAND"> +
             ((ikw<"KEY"> + lit<"("> +
               some(append<&ast::MenuEvent::keys>(ref<Expression>), lit<",">) +
               lit<")"> + option(MenuOptionText)) |
              MenuOptionText) +
             many(append<&ast::MenuEvent::body>(ref<Statement>))> {};

  struct MenuStmtR
      : rule<ikw<"MENU"> + assign<&ast::MenuStmt::title>(ref<Expression>) +
             many(append<&ast::MenuStmt::events>(ref<MenuEventBefore> |
                                                 ref<MenuEventCommand>)) +
             ikw<"END"> + ikw<"MENU">> {};

  struct MenuOptionStmtR
      : rule<assign<&ast::MenuOptionStmt::action>(
                 as<ast::MenuOptionAction::next>(ikw<"NEXT">) |
                 as<ast::MenuOptionAction::show>(ikw<"SHOW">) |
                 as<ast::MenuOptionAction::hide>(ikw<"HIDE">)) +
             ikw<"OPTION"> +
             (flag<&ast::MenuOptionStmt::all>(ikw<"ALL">) |
              append<&ast::MenuOptionStmt::options>(ref<Expression>)) +
             many(lit<","> +
                  append<&ast::MenuOptionStmt::options>(ref<Expression>))> {};

  struct ErrorStmtR
      : rule<ikw<"ERROR"> +
             some(append<&ast::ErrorStmt::items>(ref<Expression>), lit<",">) +
             option(assign<&ast::ErrorStmt::attributes>(ref<AttributeListR>))> {
  };

  struct MessageStmtR
      : rule<ikw<"MESSAGE"> +
             some(append<&ast::MessageStmt::items>(ref<Expression>), lit<",">) +
             option(
                 assign<&ast::MessageStmt::attributes>(ref<AttributeListR>))> {
  };

  struct PromptStmtR
      : rule<ikw<"PROMPT"> +
             some(append<&ast::PromptStmt::items>(ref<Expression>), lit<",">) +
             option(assign<&ast::PromptStmt::attributes>(ref<AttributeListR>)) +
             ikw<"FOR"> + option(flag<&ast::PromptStmt::isChar>(ikw<"CHAR">)) +
             assign<&ast::PromptStmt::target>(ref<ComponentRef>) +
             option(ikw<"HELP"> +
                    assign<&ast::PromptStmt::help>(ref<SignedNumber>)) +
             option(
                 assign<&ast::PromptStmt::attributes2>(ref<AttributeListR>)) +
             option(many(append<&ast::PromptStmt::events>(ref<KeyEventR>)) +
                    ikw<"END"> + ikw<"PROMPT">)> {};

  struct OptionItemLine
      : rule<assign<&ast::OptionItem::kind>(
                 as<ast::OptionKind::messageLine>(ikw<"MESSAGE">) |
                 as<ast::OptionKind::promptLine>(ikw<"PROMPT">) |
                 as<ast::OptionKind::menuLine>(ikw<"MENU">) |
                 as<ast::OptionKind::commentLine>(ikw<"COMMENT">) |
                 as<ast::OptionKind::errorLine>(ikw<"ERROR">) |
                 as<ast::OptionKind::formLine>(ikw<"FORM">)) +
             ikw<"LINE"> + assign<&ast::OptionItem::value>(ref<Expression>)> {};

  struct OptionItemAttrs
      : rule<assign<&ast::OptionItem::kind>(
                 as<ast::OptionKind::inputAttr>(ikw<"INPUT">) |
                 as<ast::OptionKind::displayAttr>(ikw<"DISPLAY">)) +
             assign<&ast::OptionItem::attributes>(ref<AttributeListR>)> {};

  struct OptionItemKeyword
      : rule<assign<&ast::OptionItem::kind>(
                 as<ast::OptionKind::inputWrap>(ikw<"INPUT"> + ikw<"WRAP">) |
                 as<ast::OptionKind::inputNoWrap>(ikw<"INPUT"> + ikw<"NO"> +
                                                  ikw<"WRAP">) |
                 as<ast::OptionKind::insertKey>(ikw<"INSERT"> + ikw<"KEY">) |
                 as<ast::OptionKind::deleteKey>(ikw<"DELETE"> + ikw<"KEY">) |
                 as<ast::OptionKind::nextKey>(ikw<"NEXT"> + ikw<"KEY">) |
                 as<ast::OptionKind::previousKey>(ikw<"PREVIOUS"> +
                                                  ikw<"KEY">) |
                 as<ast::OptionKind::acceptKey>(ikw<"ACCEPT"> + ikw<"KEY">) |
                 as<ast::OptionKind::helpFile>(ikw<"HELP"> + ikw<"FILE">) |
                 as<ast::OptionKind::helpKey>(ikw<"HELP"> + ikw<"KEY">) |
                 as<ast::OptionKind::sqlInterruptOn>(
                     ikw<"SQL"> + ikw<"INTERRUPT"> + ikw<"ON">) |
                 as<ast::OptionKind::sqlInterruptOff>(
                     ikw<"SQL"> + ikw<"INTERRUPT"> + ikw<"OFF">) |
                 as<ast::OptionKind::fieldOrderConstrained>(
                     ikw<"FIELD"> + ikw<"ORDER"> + ikw<"CONSTRAINED">) |
                 as<ast::OptionKind::fieldOrderUnconstrained>(
                     ikw<"FIELD"> + ikw<"ORDER"> + ikw<"UNCONSTRAINED">)) +
             option(assign<&ast::OptionItem::value>(ref<Expression>))> {};

  static constexpr auto OptionItemR =
      ref<OptionItemLine> | ref<OptionItemAttrs> | ref<OptionItemKeyword>;

  struct OptionsStmtR
      : rule<ikw<"OPTIONS"> +
             some(append<&ast::OptionsStmt::items>(OptionItemR), lit<",">)> {};

  struct ClearStmtR
      : rule<ikw<"CLEAR"> +
             (assign<&ast::ClearStmt::target>(
                  as<ast::ClearTarget::form>(ikw<"FORM">)) |
              (assign<&ast::ClearStmt::target>(
                   as<ast::ClearTarget::window>(ikw<"WINDOW">)) +
               assign<&ast::ClearStmt::windowName>(Name)) |
              assign<&ast::ClearStmt::target>(as<ast::ClearTarget::screen>(
                  option(ikw<"WINDOW">) + ikw<"SCREEN">)) |
              (some(append<&ast::ClearStmt::fields>(ref<Expression>),
                    lit<",">)))> {};

  struct CloseWindowStmtR : rule<ikw<"CLOSE"> + ikw<"WINDOW"> +
                                 assign<&ast::CloseWindowStmt::name>(Name)> {};
  struct CloseFormStmtR : rule<ikw<"CLOSE"> + ikw<"FORM"> +
                               assign<&ast::CloseFormStmt::name>(Name)> {};

  struct CurrentWindowStmtR
      : rule<ikw<"CURRENT"> + ikw<"WINDOW"> + ikw<"IS"> +
             (flag<&ast::CurrentWindowStmt::isScreen>(ikw<"SCREEN">) |
              assign<&ast::CurrentWindowStmt::name>(Name))> {};

  struct DisplayFormStmtR
      : rule<ikw<"DISPLAY"> + ikw<"FORM"> +
             assign<&ast::DisplayFormStmt::name>(Name) +
             option(assign<&ast::DisplayFormStmt::attributes>(
                 ref<AttributeListR>))> {};

  struct OpenFormStmtR
      : rule<ikw<"OPEN"> + ikw<"FORM"> +
             assign<&ast::OpenFormStmt::name>(ref<Expression>) + ikw<"FROM"> +
             assign<&ast::OpenFormStmt::from>(ref<Expression>)> {};

  static constexpr auto LinePos =
      (assign<&ast::WindowAttrClause::position>(
           as<ast::WindowLinePosition::first>(ikw<"FIRST">)) +
       option(lit<"+"> + assign<&ast::WindowAttrClause::offset>(LineNumber))) |
      (assign<&ast::WindowAttrClause::position>(
           as<ast::WindowLinePosition::last>(ikw<"LAST">)) +
       option(lit<"-"> + assign<&ast::WindowAttrClause::offset>(LineNumber))) |
      (!ikw<"FIRST", "LAST"> +
       assign<&ast::WindowAttrClause::line>(LineNumber));

  struct WindowLineClause
      : rule<assign<&ast::WindowAttrClause::kind>(
                 as<ast::WindowClauseKind::promptLine>(ikw<"PROMPT">) |
                 as<ast::WindowClauseKind::formLine>(ikw<"FORM">) |
                 as<ast::WindowClauseKind::menuLine>(ikw<"MENU">) |
                 as<ast::WindowClauseKind::messageLine>(ikw<"MESSAGE">)) +
             ikw<"LINE"> + LinePos> {};

  struct WindowCommentClause
      : rule<assign<&ast::WindowAttrClause::kind>(
                 as<ast::WindowClauseKind::commentLine>(ikw<"COMMENT">)) +
             ikw<"LINE"> +
             (LinePos | assign<&ast::WindowAttrClause::position>(
                            as<ast::WindowLinePosition::off>(ikw<"OFF">)))> {};

  struct OpenWindowStmtR
      : rule<
            ikw<"OPEN"> + ikw<"WINDOW"> +
            assign<&ast::OpenWindowStmt::name>(ref<Expression>) + ikw<"AT"> +
            assign<&ast::OpenWindowStmt::atRow>(ref<Expression>) + lit<","> +
            assign<&ast::OpenWindowStmt::atCol>(ref<Expression>) + ikw<"WITH"> +
            ((ikw<"FORM"> +
              assign<&ast::OpenWindowStmt::withForm>(ref<Expression>)) |
             (assign<&ast::OpenWindowStmt::rows>(ref<Expression>) +
              ikw<"ROWS"> + lit<","> +
              assign<&ast::OpenWindowStmt::cols>(ref<Expression>) +
              ikw<"COLUMNS">)) +
            option(ikw<"ATTRIBUTE", "ATTRIBUTES"> + lit<"("> +
                   some((append<&ast::OpenWindowStmt::attributes>(
                             AttributeName | ikw<"BORDER">) |
                         append<&ast::OpenWindowStmt::clauses>(
                             ref<WindowLineClause> | ref<WindowCommentClause>)),
                        lit<",">) +
                   lit<")">)> {};

  struct ScrollStmtR
      : rule<ikw<"SCROLL"> +
             some(append<&ast::ScrollStmt::fields>(ref<Expression>), lit<",">) +
             (flag<&ast::ScrollStmt::up>(ikw<"UP">) | ikw<"DOWN">)+option(
                 ikw<"BY"> +
                 assign<&ast::ScrollStmt::byCount>(ref<SignedNumber>))> {};

  // -------------------------------------------------------- Embedded SQL

  struct TableRefR
      : rule<option(assign<&ast::TableRef::qualifier>(Name) +
                    option(lit<"@"> + assign<&ast::TableRef::server>(Name)) +
                    lit<":">) +
             option(assign<&ast::TableRef::owner>(Name | ref<STRING_DQ> |
                                                  ref<STRING_SQ>) +
                    lit<".">) +
             assign<&ast::TableRef::name>(Name)> {};

  struct ColumnDefR
      : rule<assign<&ast::ColumnDef::name>(Name) +
             (assign<&ast::ColumnDef::type>(ref<TypeSpec>) |
              ((flag<&ast::ColumnDef::isByte>(ikw<"BYTE">) |
                flag<&ast::ColumnDef::isText>(ikw<"TEXT">)) +
               option(ikw<"IN"> +
                      (flag<&ast::ColumnDef::inTable>(ikw<"TABLE">) |
                       assign<&ast::ColumnDef::storeIn>(Name))))) +
             option(flag<&ast::ColumnDef::notNull>(ikw<"NOT"> + ikw<"NULL">))> {
  };

  struct UniqueConstraintR
      : rule<ikw<"UNIQUE"> + lit<"("> +
             some(append<&ast::UniqueConstraint::columns>(Name), lit<",">) +
             lit<")"> +
             option(ikw<"CONSTRAINT"> +
                    assign<&ast::UniqueConstraint::constraintName>(Name))> {};

  static constexpr auto ColumnItemR = ref<ColumnDefR> | ref<UniqueConstraintR>;

  struct CreateTableStmtR
      : rule<
            ikw<"CREATE"> +
            option(flag<&ast::CreateTableStmt::temp>(ikw<"TEMP">)) +
            ikw<"TABLE"> + assign<&ast::CreateTableStmt::name>(Name) +
            lit<"("> +
            some(append<&ast::CreateTableStmt::columns>(ColumnItemR),
                 lit<",">) +
            lit<")"> +
            option(flag<&ast::CreateTableStmt::withNoLog>(
                ikw<"WITH"> + ikw<"NO"> + ikw<"LOG">)) +
            option(ikw<"IN"> + assign<&ast::CreateTableStmt::inDbSpace>(Name)) +
            option(
                ikw<"EXTENT"> + ikw<"SIZE"> +
                assign<&ast::CreateTableStmt::extentSize>(ref<SignedNumber>)) +
            option(ikw<"NEXT"> + ikw<"SIZE"> +
                   assign<&ast::CreateTableStmt::nextSize>(ref<SignedNumber>)) +
            option(ikw<"LOCK"> + ikw<"MODE"> + lit<"("> +
                   (flag<&ast::CreateTableStmt::lockPage>(ikw<"PAGE">) |
                    flag<&ast::CreateTableStmt::lockRow>(ikw<"ROW">)) +
                   lit<")">)> {};

  struct DropTableStmtR : rule<ikw<"DROP"> + ikw<"TABLE"> +
                               assign<&ast::DropTableStmt::name>(Name)> {};

  struct IndexColumnR
      : rule<assign<&ast::IndexColumn::name>(Name) +
             option(flag<&ast::IndexColumn::desc>(ikw<"DESC">) | ikw<"ASC">)> {
  };

  struct CreateIndexStmtR
      : rule<ikw<"CREATE"> +
             option(flag<&ast::CreateIndexStmt::unique>(ikw<"UNIQUE">)) +
             option(flag<&ast::CreateIndexStmt::cluster>(ikw<"CLUSTER">)) +
             ikw<"INDEX"> + assign<&ast::CreateIndexStmt::indexName>(Name) +
             ikw<"ON"> + assign<&ast::CreateIndexStmt::tableName>(Name) +
             lit<"("> +
             some(append<&ast::CreateIndexStmt::columns>(ref<IndexColumnR>),
                  lit<",">) +
             lit<")">> {};

  struct DropIndexStmtR : rule<ikw<"DROP"> + ikw<"INDEX"> +
                               assign<&ast::DropIndexStmt::name>(Name)> {};

  struct SelectItemR : rule<assign<&ast::SelectItem::value>(ref<Expression>) +
                            option(option(ikw<"AS">) +
                                   assign<&ast::SelectItem::alias>(Name))> {};

  struct FromItemR
      : rule<option(flag<&ast::FromItem::outer>(ikw<"OUTER">)) +
             (assign<&ast::FromItem::table>(ref<TableRefR>) |
              (lit<"("> + assign<&ast::FromItem::select>(ref<SelectStmt>) +
               lit<")">)) +
             option(option(ikw<"AS">) + assign<&ast::FromItem::alias>(Name))> {
  };

  struct OrderItemR
      : rule<create<ast::OrderItem>(
            assign<&ast::OrderItem::key>(ref<Expression>) +
            option(flag<&ast::OrderItem::descending>(ikw<"DESC">) |
                   ikw<"ASC">))> {};

  struct UnionArmR
      : rule<ikw<"UNION"> + option(flag<&ast::UnionArm::all>(ikw<"ALL">)) +
             assign<&ast::UnionArm::select>(ref<SelectStmt>)> {};

  struct SelectStmt
      : rule<ikw<"SELECT"> +
             option(
                 flag<&ast::SelectStmt::all>(ikw<"ALL">) |
                 flag<&ast::SelectStmt::distinct>(ikw<"DISTINCT", "UNIQUE">)) +
             some(append<&ast::SelectStmt::items>(ref<SelectItemR>), lit<",">) +
             option(ikw<"INTO"> +
                    some(append<&ast::SelectStmt::intoVars>(ref<ComponentRef>),
                         lit<",">)) +
             ikw<"FROM"> +
             some(append<&ast::SelectStmt::from>(ref<FromItemR>), lit<",">) +
             option(ikw<"WHERE"> +
                    assign<&ast::SelectStmt::where>(ref<Expression>)) +
             option(ikw<"GROUP"> + ikw<"BY"> +
                    some(append<&ast::SelectStmt::groupBy>(ref<Expression>),
                         lit<",">)) +
             option(ikw<"HAVING"> +
                    assign<&ast::SelectStmt::having>(ref<Expression>)) +
             many(append<&ast::SelectStmt::unions>(ref<UnionArmR>)) +
             option(ikw<"ORDER"> + ikw<"BY"> +
                    some(append<&ast::SelectStmt::orderBy>(ref<OrderItemR>),
                         lit<",">)) +
             option(ikw<"INTO"> + ikw<"TEMP"> +
                    assign<&ast::SelectStmt::intoTemp>(Name)) +
             option(flag<&ast::SelectStmt::withNoLog>(ikw<"WITH"> + ikw<"NO"> +
                                                      ikw<"LOG">))> {};

  struct InsertStmtR
      : rule<ikw<"INSERT"> + ikw<"INTO"> +
             assign<&ast::InsertStmt::table>(ref<TableRefR>) +
             option(lit<"("> +
                    some(append<&ast::InsertStmt::columns>(Name), lit<",">) +
                    lit<")">) +
             ((ikw<"VALUES"> + lit<"("> +
               some(append<&ast::InsertStmt::values>(ref<Expression>),
                    lit<",">) +
               lit<")">) |
              assign<&ast::InsertStmt::select>(ref<SelectStmt>))> {};

  struct AssignmentR
      : rule<assign<&ast::Assignment::target>(ref<ComponentRef>) + lit<"="> +
             assign<&ast::Assignment::value>(ref<Expression>)> {};

  struct UpdateStmtR
      : rule<ikw<"UPDATE"> + assign<&ast::UpdateStmt::table>(ref<TableRefR>) +
             ikw<"SET"> +
             ((some(append<&ast::UpdateStmt::assignments>(ref<AssignmentR>),
                    lit<",">)) |
              (((lit<"("> +
                 some(append<&ast::UpdateStmt::starColumns>(Name), lit<",">) +
                 lit<")">) |
                flag<&ast::UpdateStmt::starTarget>(lit<"*">)) +
               lit<"="> +
               ((lit<"("> +
                 some(append<&ast::UpdateStmt::starValues>(ref<Expression>),
                      lit<",">) +
                 lit<")">) |
                flag<&ast::UpdateStmt::starValue>(lit<"*">)))) +
             option(ikw<"WHERE"> +
                    (assign<&ast::UpdateStmt::where>(ref<Expression>) |
                     (ikw<"CURRENT"> + ikw<"OF"> +
                      assign<&ast::UpdateStmt::cursorName>(Name))))> {};

  struct DeleteStmtR
      : rule<ikw<"DELETE"> + ikw<"FROM"> +
             assign<&ast::DeleteStmt::table>(ref<TableRefR>) +
             option(ikw<"WHERE"> +
                    (assign<&ast::DeleteStmt::where>(ref<Expression>) |
                     (ikw<"CURRENT"> + ikw<"OF"> +
                      assign<&ast::DeleteStmt::cursorName>(Name))))> {};

  struct LoadStmtR
      : rule<ikw<"LOAD"> + ikw<"FROM"> +
             assign<&ast::LoadStmt::source>(ref<ComponentRef> |
                                            ref<StringLitR>) +
             option(ikw<"DELIMITER"> +
                    assign<&ast::LoadStmt::delimiter>(ref<ComponentRef> |
                                                      ref<StringLitR>)) +
             ((ikw<"INSERT"> + ikw<"INTO"> +
               assign<&ast::LoadStmt::intoTable>(ref<TableRefR>) +
               option(lit<"("> +
                      some(append<&ast::LoadStmt::columns>(Name), lit<",">) +
                      lit<")">)) |
              assign<&ast::LoadStmt::insert>(ref<InsertStmtR>))> {};

  struct UnloadStmtR : rule<ikw<"UNLOAD"> + ikw<"TO"> +
                            assign<&ast::UnloadStmt::target>(ref<ComponentRef> |
                                                             ref<StringLitR>) +
                            option(ikw<"DELIMITER"> +
                                   assign<&ast::UnloadStmt::delimiter>(
                                       ref<ComponentRef> | ref<StringLitR>)) +
                            assign<&ast::UnloadStmt::select>(ref<SelectStmt>)> {
  };

  struct DeclareCursorStmtR
      : rule<ikw<"DECLARE"> + assign<&ast::DeclareCursorStmt::name>(Name) +
             option(flag<&ast::DeclareCursorStmt::scroll>(ikw<"SCROLL">)) +
             ikw<"CURSOR"> +
             option(flag<&ast::DeclareCursorStmt::withHold>(ikw<"WITH"> +
                                                            ikw<"HOLD">)) +
             ikw<"FOR"> +
             ((assign<&ast::DeclareCursorStmt::select>(ref<SelectStmt>) +
               option(
                   ikw<"FOR"> +
                   flag<&ast::DeclareCursorStmt::forUpdate>(ikw<"UPDATE">) +
                   option(ikw<"OF"> +  //
                          some(append<&ast::DeclareCursorStmt::updateColumns>(
                                   Name),
                               lit<",">)))) |
              assign<&ast::DeclareCursorStmt::insert>(ref<InsertStmtR>) |
              assign<&ast::DeclareCursorStmt::statementId>(Name))> {};

  struct CloseCursorStmtR
      : rule<ikw<"CLOSE"> + assign<&ast::CloseCursorStmt::name>(Name)> {};

  struct FetchStmtR
      : rule<ikw<"FETCH"> +
             option((assign<&ast::FetchStmt::kind>(
                         as<ast::FetchKind::relative>(ikw<"RELATIVE">) |
                         as<ast::FetchKind::absolute>(ikw<"ABSOLUTE">)) +
                     assign<&ast::FetchStmt::offset>(ref<Expression>)) |
                    assign<&ast::FetchStmt::kind>(
                        as<ast::FetchKind::next>(ikw<"NEXT">) |
                        as<ast::FetchKind::previous>(ikw<"PREVIOUS", "PRIOR">) |
                        as<ast::FetchKind::first>(ikw<"FIRST">) |
                        as<ast::FetchKind::last>(ikw<"LAST">) |
                        as<ast::FetchKind::current>(ikw<"CURRENT">))) +
             assign<&ast::FetchStmt::cursorName>(Name) +
             option(ikw<"INTO"> +
                    some(append<&ast::FetchStmt::intoVars>(ref<ComponentRef>),
                         lit<",">))> {};

  struct FlushStmtR : rule<ikw<"FLUSH"> + assign<&ast::FlushStmt::name>(Name)> {
  };

  struct OpenCursorStmtR
      : rule<ikw<"OPEN"> + assign<&ast::OpenCursorStmt::name>(Name) +
             option(ikw<"USING"> + some(append<&ast::OpenCursorStmt::usingVars>(
                                            ref<ComponentRef>),
                                        lit<",">))> {};

  struct PutStmtR
      : rule<ikw<"PUT"> + assign<&ast::PutStmt::name>(Name) +
             option(ikw<"FROM"> +
                    some(append<&ast::PutStmt::values>(ref<Expression>),
                         lit<",">))> {};

  struct PrepareStmtR
      : rule<ikw<"PREPARE"> + assign<&ast::PrepareStmt::name>(Name) +
             ikw<"FROM"> + assign<&ast::PrepareStmt::source>(ref<Expression>)> {
  };

  struct ExecuteStmtR
      : rule<ikw<"EXECUTE"> + assign<&ast::ExecuteStmt::name>(Name) +
             option(ikw<"INTO"> +
                    some(append<&ast::ExecuteStmt::intoVars>(ref<ComponentRef>),
                         lit<",">)) +
             option(ikw<"USING"> + some(append<&ast::ExecuteStmt::usingVars>(
                                            ref<ComponentRef>),
                                        lit<",">))> {};

  struct LockTableStmtR
      : rule<ikw<"LOCK"> + ikw<"TABLE"> +
             assign<&ast::LockTableStmt::table>(ref<Expression>) + ikw<"IN"> +
             (flag<&ast::LockTableStmt::share>(ikw<"SHARE">) |
              ikw<"EXCLUSIVE">)+ikw<"MODE">> {};

  struct UpdateStatisticsStmtR
      : rule<ikw<"UPDATE"> + ikw<"STATISTICS"> +
             option(
                 ikw<"FOR"> + ikw<"TABLE"> +
                 assign<&ast::UpdateStatisticsStmt::table>(ref<TableRefR>))> {};

  struct SetLockModeStmtR
      : rule<ikw<"SET"> + ikw<"LOCK"> + ikw<"MODE"> + ikw<"TO"> +
             ((flag<&ast::SetLockModeStmt::wait>(ikw<"WAIT">) +
               option(
                   assign<&ast::SetLockModeStmt::seconds>(ref<Expression>))) |
              (ikw<"NOT"> + ikw<"WAIT">))> {};

  struct SetExplainStmtR
      : rule<ikw<"SET"> + ikw<"EXPLAIN"> +
             (flag<&ast::SetExplainStmt::on>(ikw<"ON">) | ikw<"OFF">)> {};

  struct SetIsolationStmtR : rule<ikw<"SET"> + ikw<"ISOLATION"> + ikw<"TO"> +
                                  assign<&ast::SetIsolationStmt::level>(
                                      as<ast::IsolationLevel::cursorStability>(
                                          ikw<"CURSOR"> + ikw<"STABILITY">) |
                                      as<ast::IsolationLevel::dirtyRead>(
                                          ikw<"DIRTY"> + ikw<"READ">) |
                                      as<ast::IsolationLevel::committedRead>(
                                          ikw<"COMMITTED"> + ikw<"READ">) |
                                      as<ast::IsolationLevel::repeatableRead>(
                                          ikw<"REPEATABLE"> + ikw<"READ">))> {};

  struct SetLogStmtR
      : rule<ikw<"SET"> +
             option(flag<&ast::SetLogStmt::buffered>(ikw<"BUFFERED">)) +
             ikw<"LOG">> {};

  struct DatabaseDeclR
      : rule<ikw<"DATABASE"> + assign<&ast::DatabaseDecl::name>(Name) +
             option(lit<"@"> + assign<&ast::DatabaseDecl::server>(Name)) +
             option(flag<&ast::DatabaseDecl::exclusive>(ikw<"EXCLUSIVE">))> {};

  struct CloseDatabaseStmtR
      : rule<create<ast::CloseDatabaseStmt> + ikw<"CLOSE"> + ikw<"DATABASE">> {
  };

  struct TxnStmtR
      : rule<assign<&ast::TxnStmt::kind>(
            as<ast::TxnKind::begin>(ikw<"BEGIN"> + ikw<"WORK">) |
            as<ast::TxnKind::commit>(ikw<"COMMIT"> + ikw<"WORK">) |
            as<ast::TxnKind::rollback>(ikw<"ROLLBACK"> + ikw<"WORK">))> {};

  struct WheneverStmtR
      : rule<ikw<"WHENEVER"> +
             assign<&ast::WheneverStmt::condition>(
                 as<ast::WheneverCondition::notFound>(ikw<"NOT"> +
                                                      ikw<"FOUND">) |
                 as<ast::WheneverCondition::sqlError>(
                     option(ikw<"ANY">) + ikw<"SQLERROR", "ERROR">) |
                 as<ast::WheneverCondition::sqlWarning>(
                     ikw<"SQLWARNING", "WARNING">)) +
             ((assign<&ast::WheneverStmt::action>(
                  as<ast::WheneverAction::continue_>(ikw<"CONTINUE">) |
                  as<ast::WheneverAction::stop>(ikw<"STOP">))) |
              (assign<&ast::WheneverStmt::action>(
                   as<ast::WheneverAction::call>(ikw<"CALL">)) +
               assign<&ast::WheneverStmt::target>(Name)) |
              (assign<&ast::WheneverStmt::action>(
                   as<ast::WheneverAction::goto_>((ikw<"GO"> + ikw<"TO">) |
                                                  ikw<"GOTO">)) +
               option(lit<":">) + assign<&ast::WheneverStmt::target>(Name)))> {
  };

  // ---------------------------------------------------------------- Report

  struct ReportClauseMargin
      : rule<assign<&ast::ReportClause::kind>(
                 as<ast::ReportClauseKind::leftMargin>(ikw<"LEFT"> +
                                                       ikw<"MARGIN">) |
                 as<ast::ReportClauseKind::rightMargin>(ikw<"RIGHT"> +
                                                        ikw<"MARGIN">) |
                 as<ast::ReportClauseKind::topMargin>(ikw<"TOP"> +
                                                      ikw<"MARGIN">) |
                 as<ast::ReportClauseKind::bottomMargin>(ikw<"BOTTOM"> +
                                                         ikw<"MARGIN">) |
                 as<ast::ReportClauseKind::pageLength>(ikw<"PAGE"> +
                                                       ikw<"LENGTH">)) +
             assign<&ast::ReportClause::value>(ref<SignedNumber>)> {};

  struct ReportClauseTopOfPage
      : rule<assign<&ast::ReportClause::kind>(
                 as<ast::ReportClauseKind::topOfPage>(ikw<"TOP"> + ikw<"OF"> +
                                                      ikw<"PAGE">)) +
             assign<&ast::ReportClause::value>(ref<StringLitR>)> {};

  static constexpr auto ReportClauseR =
      ref<ReportClauseMargin> | ref<ReportClauseTopOfPage>;

  struct StartReportTail
      : rule<option(ikw<"TO"> +
                    (assign<&ast::OutputReport::reportTo>(ref<Expression>) |
                     (flag<&ast::OutputReport::toPipe>(ikw<"PIPE">) +
                      assign<&ast::OutputReport::reportTo>(ref<Expression>)) |
                     flag<&ast::OutputReport::toPrinter>(ikw<"PRINTER">))) +
             option(ikw<"WITH"> +
                    many(append<&ast::OutputReport::clauses>(ReportClauseR)))> {
  };

  struct StartReportStmtR
      : rule<ikw<"START"> + ikw<"REPORT"> +
             assign<&ast::StartReportStmt::name>(Name) +
             assign<&ast::StartReportStmt::output>(ref<StartReportTail>)> {};

  struct TerminateReportStmtR
      : rule<ikw<"TERMINATE"> + ikw<"REPORT"> +
             assign<&ast::TerminateReportStmt::name>(Name)> {};

  struct FinishReportStmtR : rule<ikw<"FINISH"> + ikw<"REPORT"> +
                                  assign<&ast::FinishReportStmt::name>(Name)> {
  };

  struct PauseStmtR
      : rule<ikw<"PAUSE"> +
             option(assign<&ast::PauseStmt::message>(ref<StringLitR>))> {};

  struct NeedStmtR
      : rule<ikw<"NEED"> + assign<&ast::NeedStmt::lines>(ref<Expression>) +
             ikw<"LINES">> {};

  struct PrintItemColumn
      : rule<flag<&ast::PrintItem::isColumn>(ikw<"COLUMN">) +
             assign<&ast::PrintItem::value>(ref<Expression>)> {};
  struct PrintItemPageno
      : rule<flag<&ast::PrintItem::isPageno>(ikw<"PAGENO">)> {};
  struct PrintItemLineno
      : rule<flag<&ast::PrintItem::isLineno>(ikw<"LINENO">)> {};
  struct PrintItemByte
      : rule<flag<&ast::PrintItem::isByte>(ikw<"BYTE">) +
             assign<&ast::PrintItem::value>(ref<ComponentRef>)> {};
  struct PrintItemText
      : rule<flag<&ast::PrintItem::isText>(ikw<"TEXT">) +
             assign<&ast::PrintItem::value>(ref<ComponentRef>)> {};
  struct PrintItemExpr : rule<assign<&ast::PrintItem::value>(ref<Expression>)> {
  };

  static constexpr auto PrintItemR =
      ref<PrintItemColumn> | ref<PrintItemPageno> | ref<PrintItemLineno> |
      ref<PrintItemByte> | ref<PrintItemText> | ref<PrintItemExpr>;

  struct PrintStmtR
      : rule<ikw<"PRINT"> +
             (many(append<&ast::PrintStmt::items>(PrintItemR), lit<",">) |
              (ikw<"FILE"> + assign<&ast::PrintStmt::file>(ref<StringLitR>))) +
             option(flag<&ast::PrintStmt::suppressNewline>(some(ref<SEMIS>)))> {
  };

  struct SkipStmtR
      : rule<ikw<"SKIP"> +
             ((assign<&ast::SkipStmt::count>(ref<Expression>) +
               (ikw<"LINE"> | flag<&ast::SkipStmt::lines>(ikw<"LINES">))) |
              flag<&ast::SkipStmt::toTopOfPage>(ikw<"TO"> + ikw<"TOP"> +
                                                ikw<"OF"> + ikw<"PAGE">))> {};

  struct OutputToReportStmtR
      : rule<ikw<"OUTPUT"> + ikw<"TO"> + ikw<"REPORT"> +
             assign<&ast::OutputToReportStmt::name>(Name) + lit<"("> +
             many(append<&ast::OutputToReportStmt::args>(ref<Expression>),
                  lit<",">) +
             lit<")">> {};

  static constexpr auto FormatSectionHeader =
      assign<&ast::FormatSection::kind>(
          as<ast::FormatSectionKind::pageHeader>(ikw<"PAGE"> + ikw<"HEADER">) |
          as<ast::FormatSectionKind::pageTrailer>(ikw<"PAGE"> +
                                                  ikw<"TRAILER">) |
          as<ast::FormatSectionKind::everyRow>(ikw<"ON"> + ikw<"EVERY"> +
                                               ikw<"ROW">) |
          as<ast::FormatSectionKind::lastRow>(ikw<"ON"> + ikw<"LAST"> +
                                              ikw<"ROW">)) |
      (flag<&ast::FormatSection::firstPage>(ikw<"FIRST">) +
       assign<&ast::FormatSection::kind>(as<ast::FormatSectionKind::pageHeader>(
           ikw<"PAGE"> + ikw<"HEADER">))) |
      (assign<&ast::FormatSection::kind>(
           as<ast::FormatSectionKind::beforeGroup>(ikw<"BEFORE"> +
                                                   ikw<"GROUP"> + ikw<"OF">) |
           as<ast::FormatSectionKind::afterGroup>(ikw<"AFTER"> + ikw<"GROUP"> +
                                                  ikw<"OF">)) +
       assign<&ast::FormatSection::groupVar>(ref<ComponentRef>));
  struct FormatSectionR
      : rule<FormatSectionHeader +
             many(append<&ast::FormatSection::body>(ref<Statement>))> {};

  struct FormatReportR
      : rule<
            ikw<"FORMAT"> +
            (flag<&ast::FormatReport::everyRowOnly>(ikw<"EVERY"> + ikw<"ROW">) |
             some(append<&ast::FormatReport::sections>(ref<FormatSectionR>)))> {
  };

  // -------------------------------------------------------------- Program

  struct NonPrintStatement : rule<ref<LetStmtR>                 //
                                  | ref<CallStmtR>              //
                                  | ref<CreateTableStmtR>       //
                                  | ref<DropTableStmtR>         //
                                  | ref<CreateIndexStmtR>       //
                                  | ref<DropIndexStmtR>         //
                                  | ref<InsertStmtR>            //
                                  | ref<UpdateStatisticsStmtR>  //
                                  | ref<UpdateStmtR>            //
                                  | ref<DeleteStmtR>            //
                                  | ref<SelectStmt>             //
                                  | ref<LoadStmtR>              //
                                  | ref<UnloadStmtR>            //
                                  | ref<DeclareCursorStmtR>     //
                                  | ref<CloseCursorStmtR>       //
                                  | ref<FetchStmtR>             //
                                  | ref<FlushStmtR>             //
                                  | ref<OpenCursorStmtR>        //
                                  | ref<PutStmtR>               //
                                  | ref<PrepareStmtR>           //
                                  | ref<ExecuteStmtR>           //
                                  | ref<LockTableStmtR>         //
                                  | ref<SetLockModeStmtR>       //
                                  | ref<SetExplainStmtR>        //
                                  | ref<SetIsolationStmtR>      //
                                  | ref<SetLogStmtR>            //
                                  | ref<CloseDatabaseStmtR>     //
                                  | ref<TxnStmtR>               //
                                  | ref<WheneverStmtR>          //
                                  | ref<DatabaseDeclR>          //
                                  | ref<RunStmtR>               //
                                  | ref<GotoStmtR>              //
                                  | ref<SleepStmtR>             //
                                  | ref<ExitStmtR>              //
                                  | ref<ContinueStmtR>          //
                                  | ref<ReturnStmtR>            //
                                  | ref<DeferStmtR>             //
                                  | ref<IfStmtR>                //
                                  | ref<CaseStmtR>              //
                                  | ref<WhileStmtR>             //
                                  | ref<ForStmtR>               //
                                  | ref<ForEachStmtR>           //
                                  | ref<AllocateArrayStmtR>     //
                                  | ref<DeallocateArrayStmtR>   //
                                  | ref<ResizeArrayStmtR>       //
                                  | ref<LocateStmtR>            //
                                  | ref<FreeVariablesStmtR>     //
                                  | ref<InitializeStmtR>        //
                                  | ref<ValidateStmtR>          //
                                  | ref<StartReportStmtR>       //
                                  | ref<TerminateReportStmtR>   //
                                  | ref<FinishReportStmtR>      //
                                  | ref<PauseStmtR>             //
                                  | ref<NeedStmtR>              //
                                  | ref<SkipStmtR>              //
                                  | ref<OutputToReportStmtR>    //
                                  | ref<ClearStmtR>             //
                                  | ref<CloseWindowStmtR>       //
                                  | ref<CloseFormStmtR>         //
                                  | ref<ConstructStmtR>         //
                                  | ref<CurrentWindowStmtR>     //
                                  | ref<DisplayStmtR>           //
                                  | ref<DisplayArrayStmtR>      //
                                  | ref<DisplayFormStmtR>       //
                                  | ref<ErrorStmtR>             //
                                  | ref<MessageStmtR>           //
                                  | ref<PromptStmtR>            //
                                  | ref<InputStmtR>             //
                                  | ref<InputArrayStmtR>        //
                                  | ref<MenuStmtR>              //
                                  | ref<OpenFormStmtR>          //
                                  | ref<OpenWindowStmtR>        //
                                  | ref<OptionsStmtR>           //
                                  | ref<ScrollStmtR>            //
                                  | ref<MenuOptionStmtR>        //
                                  | ref<NextFieldStmtR>> {};

  struct UnlabelledStatement
      : rule<ref<PrintStmtR> | (ref<NonPrintStatement> + many(ref<SEMIS>))> {};

  struct Statement
      : rule<(option(ikw<"LABEL">) + assign<&ast::LabeledStmt::label>(Name) +
              lit<":"> + assign<&ast::LabeledStmt::inner>(ref<Statement>)) |
             ref<UnlabelledStatement>> {};

  struct FunctionDefR
      : rule<ikw<"FUNCTION"> + assign<&ast::FunctionDef::name>(FuncName) +
             option(lit<"("> +
                    many(append<&ast::FunctionDef::params>(Name), lit<",">) +
                    lit<")">) +
             many(append<&ast::FunctionDef::types>(ref<TypeDeclR>)) +
             many(append<&ast::FunctionDef::body>(ref<Statement>)) +
             ikw<"END"> + ikw<"FUNCTION"> + many(ref<SEMIS>)> {};

  struct OutputReportR
      : rule<ikw<"OUTPUT"> +
             option(ikw<"REPORT"> + ikw<"TO"> +
                    (assign<&ast::OutputReport::reportTo>(ref<StringLitR>) |
                     (flag<&ast::OutputReport::toPipe>(ikw<"PIPE">) +
                      assign<&ast::OutputReport::reportTo>(ref<StringLitR>)) |
                     flag<&ast::OutputReport::toPrinter>(ikw<"PRINTER">))) +
             many(append<&ast::OutputReport::clauses>(ReportClauseR))> {};

  struct ReportDefR
      : rule<ikw<"REPORT"> + assign<&ast::ReportDef::name>(Name) +
             option(lit<"("> +
                    many(append<&ast::ReportDef::params>(Name), lit<",">) +
                    lit<")">) +
             many(append<&ast::ReportDef::types>(ref<TypeDeclR>)) +
             option(assign<&ast::ReportDef::output>(ref<OutputReportR>)) +
             option(
                 ikw<"ORDER"> +
                 option(flag<&ast::ReportDef::orderExternal>(ikw<"EXTERNAL">)) +
                 ikw<"BY"> +
                 some(append<&ast::ReportDef::orderBy>(ref<ComponentRef>),
                      lit<",">)) +
             option(assign<&ast::ReportDef::format>(ref<FormatReportR>)) +
             ikw<"END"> + ikw<"REPORT"> + many(ref<SEMIS>)> {};

  struct GlobalsDeclR
      : rule<ikw<"GLOBALS"> +
             (assign<&ast::GlobalsDecl::fromFile>(ref<STRING_DQ> |
                                                  ref<STRING_SQ>) |
              (many(append<&ast::GlobalsDecl::types>(ref<TypeDeclR>)) +
               ikw<"END"> + ikw<"GLOBALS">)) +
             many(ref<SEMIS>)> {};

  struct MainBlockR
      : rule<ikw<"MAIN"> +
             many(append<&ast::MainBlock::types>(ref<TypeDeclR>)) +
             many(append<&ast::MainBlock::body>(ref<Statement>)) + ikw<"END"> +
             ikw<"MAIN"> + many(ref<SEMIS>)> {};

  struct ProgramR
      : rule<many(ref<SEMIS>) +
             option(assign<&ast::Program::database>(ref<DatabaseDeclR>) +
                    many(ref<SEMIS>)) +
             option(assign<&ast::Program::globals>(ref<GlobalsDeclR>)) +
             many(append<&ast::Program::types>(ref<TypeDeclR>)) +
             many(append<&ast::Program::definitions>(ref<FunctionDefR> |
                                                     ref<ReportDefR>)) +
             option(assign<&ast::Program::main>(ref<MainBlockR>)) +
             many(append<&ast::Program::definitions>(ref<FunctionDefR> |
                                                     ref<ReportDefR>))> {};

  using entry = ProgramR;
  using ignored =
      list<WS, SL_COMMENT, SL_COMMENT2, BLOCK_COMMENT, CLASSIC_LINE>;
};

}  // namespace informix
