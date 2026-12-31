// The bcpl language: its grammar.
#pragma once

#include "bcpl/ast.hpp"
#include "cursiv/grammar/GrammarSpec.hpp"

namespace bcpl {

inline constexpr auto section_tag = [](std::string_view text) {
  using Result = cursiv::ConversionResult<std::string_view>;
  if (text == "{" || text == "}") return Result::ok({});
  if (text.size() < 2 || text[0] != '$' || (text[1] != '(' && text[1] != ')'))
    return Result::err("Incomplete BCPL section bracket.");
  return Result::ok(text.substr(2));
};

struct Bcpl : cursiv::GrammarSpec {
  // Identifiers absorb '.' and digits (`a.b`, `x1`), so a keyword must not
  // be followed by any of those bytes either, or "IFx" would still lex as
  // the keyword `IF` plus a name.
  static constexpr auto word_boundary = cr<"a-zA-Z0-9._">;

  struct WS : terminal<some(cr<R"( \t\n\r)">)> {};
  struct SL_COMMENT : terminal<lit<"//"> + many(cr<R"(^\r\n)">)> {};
  struct ML_COMMENT
      : terminal<lit<"/*"> +
                 many(ref<ML_COMMENT> | (!lit<"/*"> + !lit<"*/"> + any)) +
                 lit<"*/">> {};

  struct IdentTok : terminal<cr<"a-zA-Z"> + many(cr<"a-zA-Z0-9._">)> {};

  static constexpr auto DecimalDigits = d + many(d | lit<"_">);
  template <auto Digit>
  static constexpr auto RadixDigits =
      many(lit<"_">) + some(Digit + many(lit<"_">));
  struct Digits : terminal<DecimalDigits> {};
  struct OctalNumber
      : terminal<lit<"#"> + option(cr<"oO">) + RadixDigits<cr<"0-7">>> {};
  struct HexNumber
      : terminal<(lit<"#X"> | lit<"#x">)+RadixDigits<cr<"0-9A-Fa-f">>> {};
  struct BinaryNumber
      : terminal<(lit<"#B"> | lit<"#b">)+RadixDigits<cr<"01">>> {};
  static constexpr auto Exponent = cr<"eE"> + option(cr<"+-">) + DecimalDigits;
  static constexpr auto FloatBody =
      (DecimalDigits + lit<".", !lit<".">> + many(d | lit<"_">) +
       option(Exponent)) |
      (lit<"."> + DecimalDigits + option(Exponent)) |
      (DecimalDigits + Exponent);
  struct FloatNumber : terminal<FloatBody> {};

  // The Cintsys text reader skips carriage returns inside literals.
  static constexpr auto CarriageReturns = many(lit<"\r">);
  static constexpr auto Star = lit<"*"> + CarriageReturns;
  static constexpr auto Slash = lit<"/"> + CarriageReturns;
  static constexpr auto Hash = lit<"#"> + CarriageReturns;
  static constexpr auto Hex = cr<"0-9a-fA-F">;
  static constexpr auto Oct = cr<"0-7">;
  static constexpr auto DigitSeparators = many(cr<R"(_\r)">);
  template <auto Digit, unsigned Max>
  static constexpr auto escapeDigits =
      DigitSeparators + repeat<1, Max>(Digit + DigitSeparators);
  static constexpr auto UseUtf8 = Star + Hash + cr<"uU"> + CarriageReturns;
  static constexpr auto UseGb2312 = Star + Hash + cr<"gG"> + CarriageReturns;
  static constexpr auto UtfCode =
      Star + Hash + ((Hash + escapeDigits<Hex, 8>) | escapeDigits<Hex, 4>);
  static constexpr auto GbCode = Star + Hash + escapeDigits<d, 4>;
  static constexpr auto ByteEscape =
      Star +
      ((cr<"xX"> + escapeDigits<Hex, 2>) |
       (cr<"0-3"> + DigitSeparators + repeat<0, 2>(Oct + DigitSeparators)) |
       (cr<"4-7"> + DigitSeparators + option(Oct + DigitSeparators) +
        !cr<R"(_\r0-7)">) |
       cr<R"(nNcCpPsSbBtTeE"'*)">);
  static constexpr auto FormatSpace =
      (cr<R"( \t\n\f)"> + CarriageReturns) |
      (Slash + Slash + many(cr<R"(^\n\f)">) + cr<R"(\n\f)"> + CarriageReturns);
  static constexpr auto Formatting =
      Star + ((some(FormatSpace) + option(Slash)) | Slash) + Star;
  // After a continuation or encoding switch, the next character is data, even a
  // quote.
  static constexpr auto Switches = many(Formatting | UseUtf8 | UseGb2312);
  static constexpr auto CharByte = &cr<R"(\x00-\x7f)"> + cr<R"(^*\r\n)">;
  static constexpr auto StringChar = cr<R"(^"*\r\n)">;
  template <auto Plain, auto Code>
  static constexpr auto contents =
      (Plain | ByteEscape | Code) + CarriageReturns;
  template <auto Code>
  static constexpr auto textChar =
      contents<StringChar, Code> |
      (some(Formatting) + contents<(StringChar | lit<"\"">), Code>);
  template <auto Mode, auto Code>
  static constexpr auto textRun =
      Mode + many(Formatting) + contents<(StringChar | lit<"\"">), Code> +
      many(textChar<Code>);
  struct CharConst
      : terminal<lit<"'"> + CarriageReturns +
                 ((many(Formatting) + contents<CharByte, UtfCode>) |
                  (Switches +
                   ((UseUtf8 + many(Formatting) + contents<CharByte, UtfCode>) |
                    (UseGb2312 + many(Formatting) +
                     contents<CharByte, GbCode>)))) +
                 lit<"'">> {};
  struct StringConst
      : terminal<lit<"\""> + CarriageReturns + many(textChar<UtfCode>) +
                 many(Switches + (textRun<UseUtf8, UtfCode> |
                                  textRun<UseGb2312, GbCode>)) +
                 lit<"\"">> {};

  struct SignedNumber
      : terminal<option(cr<"+-">) + (FloatBody | ref<OctalNumber> |
                                     ref<HexNumber> | ref<BinaryNumber> |
                                     DecimalDigits)> {};

  // Builds a node: most name sites hold `Ident*`. Where a field is a bare
  // `string_view` instead, the raw `IdentTok` is used directly.
  struct Identifier : rule<option(flag<&ast::Ident::floating>(kw<"FLT">)) +
                           assign<&ast::Ident::name>(ref<IdentTok>)> {};

  static constexpr auto MultOp = lit<"*"> | lit<"/"> | kw<"MOD", "REM"> |
                                 lit<"#*"> | lit<"#/"> | kw<"#MOD", "#REM">;
  static constexpr auto AddOp = lit<"+"> | lit<"-"> | lit<"#+"> | lit<"#-">;
  static constexpr auto Relop = lit<"="> | kw<"EQ"> | lit<"~="> | kw<"NE"> |
                                lit<"<="> | lit<"<"> | lit<">="> | lit<">"> |
                                lit<"#="> | lit<"#~="> | lit<"#<="> |
                                lit<"#<"> | lit<"#>="> | lit<"#>">;
  static constexpr auto ShiftOp = lit<"<<"> | lit<">>">;
  static constexpr auto EqvOp = kw<"EQV", "XOR", "NEQV">;
  static constexpr auto Fcond = lit<"->"> | lit<"#->">;
  static constexpr auto RangeOp = lit<".."> | lit<"#..">;
  static constexpr auto Jcom = kw<"NEXT", "EXIT", "BREAK", "LOOP", "ENDCASE">;
  static constexpr auto AssOp =
      lit<":="> | lit<"*:="> | lit<"/:="> | kw<"MOD:="> | lit<"+:="> |
      lit<"~:="> | lit<"#:="> | lit<"#*:="> | lit<"#/:="> | kw<"#MOD:="> |
      lit<"-:="> | lit<"#+:="> | lit<"#-:="> | lit<"#~:="> | lit<"<<:="> |
      lit<">>:="> | lit<"&:="> | lit<"|:="> | kw<"EQV:=", "NEQV:=", "XOR:=">;
  static constexpr auto TagChar = w | lit<".", !lit<".">>;
  struct OPEN_SECTION
      : terminal<as<section_tag>(lit<"{"> | (lit<"$("> + many(TagChar)))> {};
  struct CLOSE_SECTION
      : terminal<as<section_tag>(lit<"}"> | (lit<"$)"> + many(TagChar)))> {};
  static constexpr auto OB = ref<OPEN_SECTION>;
  static constexpr auto CB = ref<CLOSE_SECTION>;
  static constexpr auto Bpat =
      ref<SignedNumber> | kw<"TRUE", "FALSE"> | lit<"?"> | ref<CharConst>;
  // One or more semicolons, or nothing where a newline sits in the gap:
  // BCPL's only other statement separator.
  static constexpr auto Semi = some(lit<";">) | gap::line;

  struct ConstExpr;
  struct Expression;
  struct Command;
  struct ListedCommand;
  struct PatternList;
  struct PostfixExpr;
  struct MultExpr;
  struct ShiftExpr;

  // -- Constant expressions (8.8.4): no postfix, no relational/logical
  // levels, no `nonl` gating -- a smaller, ungated grammar of its own. --

  struct ConstPrimary
      : rule<assign<&ast::CharLit::text>(ref<CharConst>)  //
             | assign<&ast::NumberLit::text>(ref<OctalNumber> | ref<HexNumber> |
                                             ref<Digits> | ref<BinaryNumber> |
                                             ref<FloatNumber>)  //
             | ref<Identifier>                                  //
             | flag<&ast::BoolLit::value>(kw<"TRUE">)           //
             | create<ast::BoolLit>(kw<"FALSE">)                //
             | create<ast::UndefLit>(lit<"?">)                  //
             | (lit<"("> + assign<&ast::GroupExpr::inner>(ref<ConstExpr>) +
                lit<")">)> {};

  struct ConstUnary
      : rule<(assign<&ast::PrefixExpr::op>(AddOp) +
              assign<&ast::PrefixExpr::operand>(ref<ConstPrimary>))  //
             | ref<ConstPrimary>> {};

  struct ConstExpr : infix<ConstUnary, ast::BinaryExpr,
                           levels(left(MultOp),    //
                                  left(AddOp),     //
                                  left(ShiftOp),   //
                                  left(lit<"&">),  //
                                  left(lit<"|">))> {};

  struct Fname
      : rule<kw<"FLT"> + assign<&ast::FlnamePattern::name>(ref<IdentTok>)> {};

  struct Sp
      : rule<(assign<&ast::RelPattern::op>(Relop) +
              (assign<&ast::RelPattern::value>(Bpat)  //
               | (lit<"("> + assign<&ast::RelPattern::expr>(ref<Expression>) +
                  lit<")">)))                       //
             | assign<&ast::JcomPattern::op>(Jcom)  //
             | (lit<"("> + assign<&ast::GroupPattern::body>(ref<PatternList>) +
                lit<")">)  //
             |
             (flag<&ast::GroupPattern::bracket>(lit<"[">) +
              assign<&ast::GroupPattern::body>(ref<PatternList>) + lit<"]">)  //
             | (assign<&ast::ValuePattern::value>(Bpat) +
                option(assign<&ast::ValuePattern::rangeOp>(RangeOp) +
                       assign<&ast::ValuePattern::rangeValue>(Bpat)))  //
             | ref<Fname>> {};

  struct PatternTermFirst : rule<assign<&ast::PatternTerm::term>(ref<Sp>)> {};
  struct PatternTermJoined
      : rule<option(assign<&ast::PatternTerm::join>(lit<","> | lit<"|">)) +
             assign<&ast::PatternTerm::term>(ref<Sp>)> {};
  struct PatternList
      : rule<append<&ast::PatternList::items>(ref<PatternTermFirst>) +
             many(append<&ast::PatternList::items>(ref<PatternTermJoined>))> {};

  struct MatchClause
      : rule<lit<":"> +
             option(assign<&ast::MatchClause::pattern>(ref<PatternList>)) +
             (assign<&ast::MatchClause::result>(lit<"->"> + ref<Expression>)  //
              | assign<&ast::MatchClause::action>(kw<"BE"> + ref<Command>))> {};

  // Spliced into the enclosing `MatchExpr` below, not its own rule: its
  // writes target `MatchExpr`, not a class of its own.
  static constexpr auto Mlist =
      some(append<&ast::MatchExpr::clauses>(ref<MatchClause>)) +
      option(lit<".">);

  struct Primary
      : rule<ref<Identifier>                                //
             | assign<&ast::CharLit::text>(ref<CharConst>)  //
             | assign<&ast::NumberLit::text>(ref<OctalNumber> | ref<HexNumber> |
                                             ref<Digits> | ref<BinaryNumber> |
                                             ref<FloatNumber>)  //
             | flag<&ast::BoolLit::value>(kw<"TRUE">)           //
             | create<ast::BoolLit>(kw<"FALSE">)                //
             | create<ast::UndefLit>(lit<"?">)                  //
             | assign<&ast::StringLit::text>(ref<StringConst>)  //
             | (kw<"SLCT"> + assign<&ast::SelectExpr::a>(ref<Expression>) +
                option(lit<":"> + assign<&ast::SelectExpr::b>(ref<Expression>) +
                       option(lit<":"> + assign<&ast::SelectExpr::c>(
                                             ref<Expression>))))  //
             | assign<&ast::KeywordExpr::text>(
                   kw<"NEXT", "EXIT", "BREAK", "LOOP", "ENDCASE">)  //
             | (lit<"("> + assign<&ast::GroupExpr::inner>(ref<Expression>) +
                lit<")">)  //
             | (assign<&ast::PrefixExpr::op>(kw<"FLOAT", "FIX"> | lit<"!"> |
                                             lit<"@">) +
                assign<&ast::PrefixExpr::operand>(ref<PostfixExpr>))  //
             |
             (assign<&ast::PrefixExpr::op>(lit<"+"> | lit<"-"> | kw<"ABS"> |
                                           lit<"#+"> | lit<"#-"> | kw<"#ABS">) +
              assign<&ast::PrefixExpr::operand>(ref<MultExpr>))  //
             | (assign<&ast::PrefixExpr::op>(kw<"NOT"> | lit<"~">) +
                assign<&ast::PrefixExpr::operand>(ref<ShiftExpr>))  //
             // A table takes every value that follows it.
             | (kw<"TABLE"> +
                some(append<&ast::TableExpr::values>(ref<Expression>),
                     lit<",">) +
                !lit<",">)  //
             | (lit<"#("> +
                some(append<&ast::VecAllocExpr::values>(ref<Expression>),
                     lit<",">) +
                lit<")">)  //
             | (assign<&ast::MatchExpr::kind>(kw<"MATCH", "EVERY">) + lit<"("> +
                some(append<&ast::MatchExpr::scrutinees>(ref<Expression>),
                     lit<",">) +
                lit<")"> + Mlist)  //
             | (kw<"VALOF"> + assign<&ast::ValofExpr::body>(ref<Command>))> {};

  // An operator must start on the same line as the left operand.
  // Its right operand can start on the next line.

  // Call, index, and the OF/::/!/% suffixes all share BCPL's tightest tier.
  struct PostfixExpr
      : rule<ref<Primary> +
             many(!gap::line +
                  (nest<&ast::CallExpr::callee>(
                       option(flag<&ast::CallExpr::method>(lit<"#">)) +
                       lit<"("> +
                       many(append<&ast::CallExpr::args>(ref<Expression>),
                            lit<",">) +
                       lit<")">)  //
                   | nest<&ast::IndexExpr::array>(
                         lit<"["> +
                         assign<&ast::IndexExpr::index>(ref<Expression>) +
                         lit<"]">)  //
                   | nest<&ast::BinaryExpr::left>(
                         assign<&ast::BinaryExpr::op>(kw<"OF"> | lit<"::"> |
                                                      lit<"!"> | lit<"%">) +
                         assign<&ast::BinaryExpr::right>(ref<PostfixExpr>))))> {
  };

  struct MultExpr
      : infix<PostfixExpr, ast::BinaryExpr, left(!gap::line + MultOp)> {};

  struct ShiftExpr : infix<MultExpr, ast::BinaryExpr,
                           levels(left(!gap::line + AddOp),
                                  left(!gap::line + Relop),
                                  left(!gap::line + ShiftOp))> {};

  // `&`, `|` and equivalence levels.
  struct EqvExpr : infix<ShiftExpr, ast::BinaryExpr,
                         levels(left(!gap::line + lit<"&">),  //
                                left(!gap::line + lit<"|">),  //
                                left(!gap::line + EqvOp))> {};

  struct Expression
      : rule<(assign<&ast::CondExpr::cond>(ref<EqvExpr>) + !gap::line +
              assign<&ast::CondExpr::op>(Fcond) +
              assign<&ast::CondExpr::thenValue>(ref<Expression>) + lit<","> +
              assign<&ast::CondExpr::elseValue>(ref<Expression>))  //
             | ref<EqvExpr>> {};

  // -- Declarations (8.8.6) --

  struct ManifestItem
      : rule<assign<&ast::ManifestItem::name>(ref<Identifier>) +
             option((lit<"="> | kw<"EQ">)+assign<&ast::ManifestItem::value>(
                 ref<ConstExpr>))> {};

  struct ManifestDecl
      : rule<kw<"MANIFEST"> + assign<&ast::ManifestDecl::openTag>(OB) +
             option(some(append<&ast::ManifestDecl::items>(ref<ManifestItem>),
                         Semi) +
                    option(lit<";">)) +
             assign<&ast::ManifestDecl::closeTag>(CB)> {};

  struct StaticDecl
      : rule<kw<"STATIC"> + assign<&ast::StaticDecl::openTag>(OB) +
             option(some(append<&ast::StaticDecl::items>(ref<ManifestItem>),
                         Semi) +
                    option(lit<";">)) +
             assign<&ast::StaticDecl::closeTag>(CB)> {};

  struct GlobalItem : rule<assign<&ast::GlobalItem::name>(ref<Identifier>) +
                           option(lit<":"> + assign<&ast::GlobalItem::value>(
                                                 ref<ConstExpr>))> {};

  struct GlobalDecl
      : rule<kw<"GLOBAL"> + assign<&ast::GlobalDecl::openTag>(OB) +
             option(
                 some(append<&ast::GlobalDecl::items>(ref<GlobalItem>), Semi) +
                 option(lit<";">)) +
             assign<&ast::GlobalDecl::closeTag>(CB)> {};

  struct SimpleDef
      : rule<some(append<&ast::SimpleDef::names>(ref<Identifier>), lit<",">) +
             (lit<"="> | kw<"EQ">)+some(
                 append<&ast::SimpleDef::values>(ref<Expression>), lit<",">)> {
  };

  struct VectorDef : rule<assign<&ast::VectorDef::name>(ref<Identifier>) +
                          (lit<"="> | kw<"EQ">)+kw<"VEC"> +
                          assign<&ast::VectorDef::size>(ref<ConstExpr>)> {};

  struct FunctionDef
      : rule<assign<&ast::FunctionDef::name>(ref<Identifier>) + lit<"("> +
             many(append<&ast::FunctionDef::params>(ref<Identifier>),
                  lit<",">) +
             lit<")"> +
             (lit<"="> |
              kw<"EQ">)+assign<&ast::FunctionDef::body>(ref<Expression>)> {};

  struct RoutineDef
      : rule<assign<&ast::RoutineDef::name>(ref<Identifier>) + lit<"("> +
             many(append<&ast::RoutineDef::params>(ref<Identifier>), lit<",">) +
             lit<")"> + kw<"BE"> +
             assign<&ast::RoutineDef::body>(ref<Command>)> {};

  struct Definition : rule<ref<SimpleDef> | ref<VectorDef> | ref<FunctionDef> |
                           ref<RoutineDef>> {};

  struct LetDecl
      : rule<kw<"LET"> +
             some(append<&ast::LetDecl::definitions>(ref<Definition>),
                  kw<"AND">)> {};

  struct Declaration : rule<ref<LetDecl> | ref<ManifestDecl> | ref<StaticDecl> |
                            ref<GlobalDecl>> {};

  // -- Commands (8.8.8-8.8.10) --

  // Spliced into the enclosing `AssignStmt` below: its writes target
  // `AssignStmt`, not a class of its own.
  static constexpr auto LhsList =
      some(append<&ast::AssignStmt::targets>(ref<Expression>), lit<",">);

  struct AssignStmtRule
      : rule<LhsList + assign<&ast::AssignStmt::op>(AssOp) +
             some(append<&ast::AssignStmt::values>(ref<Expression>),
                  lit<",">)> {};

  struct SimpleStmt : rule<assign<&ast::SimpleStmt::kw>(
                          kw<"BREAK", "LOOP", "ENDCASE", "RETURN", "FINISH">)> {
  };

  struct GotoStmt
      : rule<kw<"GOTO"> + assign<&ast::GotoStmt::target>(ref<Expression>)> {};

  // A call used as a statement is one call layer over a bare primary, not
  // the general postfix chain: `f(x)(y)` is not a statement, only an
  // expression.
  struct RoutineCmd
      : rule<assign<&ast::CallStmt::callee>(ref<Primary>) +
             option(flag<&ast::CallStmt::method>(lit<"#">)) + lit<"("> +
             many(append<&ast::CallStmt::args>(ref<Expression>), lit<",">) +
             lit<")">> {};

  struct ResultisStmt : rule<kw<"RESULTIS"> + assign<&ast::ResultisStmt::value>(
                                                  ref<Expression>)> {};

  struct CompoundStmt
      : rule<assign<&ast::CompoundStmt::openTag>(OB) +
             many(append<&ast::CompoundStmt::commands>(ref<ListedCommand>),
                  Semi) +
             assign<&ast::CompoundStmt::closeTag>(CB)> {};

  struct SwitchonStmt
      : rule<kw<"SWITCHON"> +
             assign<&ast::SwitchonStmt::value>(ref<Expression>) + kw<"INTO"> +
             assign<&ast::SwitchonStmt::body>(ref<CompoundStmt>)> {};

  struct Block
      : rule<assign<&ast::Block::openTag>(OB) +
             some(append<&ast::Block::declarations>(ref<Declaration>), Semi) +
             option(Semi +
                    many(append<&ast::Block::commands>(ref<ListedCommand>),
                         Semi)) +
             assign<&ast::Block::closeTag>(CB)> {};

  // Every form `REPEAT`/`REPEATUNTIL`/`REPEATWHILE` may suffix, one rule.
  struct BaseStmt
      : rule<(ref<RoutineCmd> | ref<AssignStmtRule> | ref<SimpleStmt> |
              ref<GotoStmt> | ref<ResultisStmt> | ref<SwitchonStmt> |
              ref<CompoundStmt> | (ref<Block>)) +
             many(nest<&ast::RepeatStmt::body>(
                 assign<&ast::RepeatStmt::kind>(kw<"REPEAT">)  //
                 | (assign<&ast::RepeatStmt::kind>(kw<"REPEATUNTIL">) +
                    assign<&ast::RepeatStmt::cond>(ref<Expression>))  //
                 | (assign<&ast::RepeatStmt::kind>(kw<"REPEATWHILE">) +
                    assign<&ast::RepeatStmt::cond>(ref<Expression>))))> {};

  struct UntilStmt
      : rule<kw<"UNTIL"> + assign<&ast::UntilStmt::cond>(ref<Expression>) +
             kw<"DO"> + assign<&ast::UntilStmt::body>(ref<Command>)> {};

  struct WhileStmt
      : rule<kw<"WHILE"> + assign<&ast::WhileStmt::cond>(ref<Expression>) +
             kw<"DO"> + assign<&ast::WhileStmt::body>(ref<Command>)> {};

  struct ForStmt
      : rule<kw<"FOR"> + assign<&ast::ForStmt::var>(ref<Identifier>) +
             (lit<"="> |
              kw<"EQ">)+assign<&ast::ForStmt::from>(ref<Expression>) +
             kw<"TO"> + assign<&ast::ForStmt::to>(ref<Expression>) +
             option(kw<"BY"> + assign<&ast::ForStmt::by>(ref<ConstExpr>)) +
             option(kw<"DO">) + assign<&ast::ForStmt::body>(ref<Command>)> {};

  struct TestStmt
      : rule<kw<"TEST"> + assign<&ast::TestStmt::cond>(ref<Expression>) +
             option(kw<"THEN", "DO">) +
             assign<&ast::TestStmt::thenBranch>(ref<Command>) +
             kw<"ELSE", "OR"> +
             assign<&ast::TestStmt::elseBranch>(ref<Command>)> {};

  struct IfStmt : rule<kw<"IF"> + assign<&ast::IfStmt::cond>(ref<Expression>) +
                       option(kw<"THEN", "DO">) +
                       assign<&ast::IfStmt::thenBranch>(ref<Command>)> {};

  struct UnlessStmt
      : rule<kw<"UNLESS"> + assign<&ast::UnlessStmt::cond>(ref<Expression>) +
             option(kw<"THEN", "DO">) +
             assign<&ast::UnlessStmt::thenBranch>(ref<Command>)> {};

  struct UnlabelledCommand
      : rule<ref<BaseStmt> | ref<UntilStmt> | ref<WhileStmt> | ref<ForStmt> |
             ref<UnlessStmt> | ref<TestStmt> | ref<IfStmt>> {};

  struct LabelPrefix
      : rule<assign<&ast::LabelPrefix::name>(ref<IdentTok>) + lit<":">> {};

  struct CasePrefix
      : rule<kw<"CASE"> + assign<&ast::CasePrefix::value>(ref<ConstExpr>) +
             lit<":">> {};

  struct DefaultPrefix
      : rule<create<ast::DefaultPrefix>(kw<"DEFAULT"> + lit<":">)> {};

  struct Prefix
      : rule<ref<LabelPrefix> | ref<CasePrefix> | ref<DefaultPrefix>> {};

  struct Command
      : rule<(many(append<&ast::Command::prefixes>(ref<Prefix>)) +
              assign<&ast::Command::body>(ref<UnlabelledCommand>))  //
             | some(append<&ast::Command::prefixes>(ref<Prefix>))> {};

  // A command between section brackets. Labels that end a line belong to the
  // next command: only a `;` or the closing bracket leaves them alone.
  struct ListedCommand
      : rule<(some(append<&ast::Command::prefixes>(ref<Prefix>)) +
              (assign<&ast::Command::body>(ref<UnlabelledCommand>) |
               &(lit<";"> | CB)))  //
             | assign<&ast::Command::body>(ref<UnlabelledCommand>)> {};

  struct Directive : rule<assign<&ast::Directive::kw>(kw<"GET", "SECTION">) +
                          assign<&ast::Directive::text>(ref<StringConst>)> {};

  struct Program
      : rule<many(append<&ast::Program::directives>(ref<Directive>)) +
             some(append<&ast::Program::declarations>(ref<Declaration>),
                  Semi)> {};

  using entry = Program;
  using ignored = WS;
  using hidden = list<ML_COMMENT, SL_COMMENT>;
};

}  // namespace bcpl
