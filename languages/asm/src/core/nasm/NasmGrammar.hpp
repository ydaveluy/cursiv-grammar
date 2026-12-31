// The NASM language: instruction names are identifiers, while register
// names are recognized in operand positions. New opcodes need no grammar edit.
#pragma once

#include <charconv>
#include <cstdint>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "nasm/ast.hpp"

namespace nasm {

namespace detail {

inline constexpr auto name_text = [](std::string_view text) {
  using Result = cursiv::ConversionResult<std::string_view>;
  if (!text.empty() && text.front() == '$') text.remove_prefix(1);
  if (text.empty()) return Result::err("Incomplete NASM identifier.");
  return Result::ok(text);
};

// Quotes off; the token graph admits no escapes (`~'"'*` / `~'\''*`), so the
// body is exactly what is between the quotes.
inline constexpr auto unquote = [](std::string_view t) {
  return t.substr(1, t.size() - 2);
};

}  // namespace detail

struct Nasm : cursiv::GrammarSpec {
  // `.`, `?`, `$`, `#`, `@`, `~` continue a name; a keyword must not run into
  // any of them either, or `mov.foo`/`byte?` would split wrong.
  static constexpr auto word_boundary = cr<"a-zA-Z0-9_$#@~.?">;

  struct WS : terminal<some(cr<R"( \t)">)> {};
  struct EOL : terminal<some(cr<R"(\r\n)">)> {};
  struct COMMENT : terminal<lit<";"> + many(cr<R"(^\r\n)">)> {};

  // The eighteen `%directive` names, each followed by anything up to the
  // newline; entirely discarded, like NASM's own preprocessor pass.
  struct PREPROC
      : terminal<lit<"%"> +
                 (lit<"xdefine"> | lit<"ixdefine"> | lit<"defstr"> |
                  lit<"deftok"> | lit<"defalias"> | lit<"undefalias"> |
                  lit<"undef"> | lit<"define"> | lit<"strcat"> | lit<"strlen"> |
                  lit<"substr"> | lit<"pathsearch"> | lit<"include"> |
                  lit<"depend"> | lit<"assign"> | lit<"iassign"> | lit<"use"> |
                  lit<"line"> | lit<"clear">)+many(cr<R"(^\r\n)">)> {};

  // `%macro ... %endmacro`, verbatim, body included: NASM macro bodies (with
  // `%1`-style parameter references) are never parsed, only invocations are.
  struct MACROBLOCK : terminal<through(lit<"%macro">, lit<"%endmacro">)> {};

  static constexpr auto NameHead = cr<"a-zA-Z._?">;
  static constexpr auto NameTail = cr<"a-zA-Z0-9_$#@~.?">;
  struct NAME : terminal<as<detail::name_text>(option(lit<"$">) + NameHead +
                                               many(NameTail))> {};

  // `NAME (MINUS NAME)+` -- a hyphenated warning class, e.g. `no-deprecated`.
  struct WARNING_NAME : terminal<NameHead + many(NameTail) +
                                 some(lit<"-"> + NameHead + many(NameTail))> {};

  struct DECIMAL_INTEGER
      : terminal<(d + many(cr<"0-9_">) + option(cr<"dDtT">)) |
                 (cr<"0"> + cr<"dDtT"> + d + many(cr<"0-9_">))> {};

  struct OCT_INTEGER
      : terminal<(cr<"0-7"> + many(cr<"0-7_">) + cr<"qQoO">) |
                 (cr<"0"> + cr<"qQoO"> + cr<"0-7"> + many(cr<"0-7_">))> {};

  struct HEX_INTEGER : terminal<(d + many(cr<"0-9A-Fa-f_">) + cr<"hHxX">) |
                                (lit<"$"> + d + many(cr<"0-9A-Fa-f_">)) |
                                (cr<"0"> + cr<"xXhH"> + cr<"0-9A-Fa-f"> +
                                 many(cr<"0-9A-Fa-f_">))> {};

  struct BIN_INTEGER
      : terminal<(cr<"01"> + many(cr<"01_">) + cr<"bByY">) |
                 (cr<"0"> + cr<"bByY"> + cr<"01"> + many(cr<"01_">))> {};

  static constexpr auto Sign = cr<"+-">;
  static constexpr auto DecimalDigits = d + many(cr<"0-9_">);
  // The pinned native reader treats an empty/underscore-only exponent as zero.
  static constexpr auto DecimalExponent =
      cr<"eE"> + option(Sign) + many(cr<"0-9_">);
  // A bare final p is a packed-BCD suffix in NASM, not a binary exponent.
  static constexpr auto BinaryExponent =
      cr<"pP"> + ((Sign + many(cr<"0-9_">)) | some(cr<"0-9_">));
  // Preserve the spelling: NASM has binary/octal/hex reals and 80/128-bit
  // formats whose values cannot be represented by a host double.
  static constexpr auto HexMantissa = cr<"0-9A-Fa-f"> + many(cr<"0-9A-Fa-f_">);
  static constexpr auto BinMantissa = cr<"01"> + many(cr<"01_">);
  static constexpr auto OctMantissa = cr<"0-7"> + many(cr<"0-7_">);
  template <auto Digits, auto Head = Digits>
  static constexpr auto BasedFloat =
      Head + ((lit<"."> + many(Digits | lit<"_">) + option(BinaryExponent)) |
              BinaryExponent);
  struct FLOAT_NUMBER
      : terminal<(DecimalDigits +
                  ((lit<"."> + many(cr<"0-9_">) + option(DecimalExponent)) |
                   DecimalExponent)) |
                 (lit<"0"> + cr<"xXhH"> + BasedFloat<HexMantissa>) |
                 (lit<"$"> +
                  BasedFloat<HexMantissa, d + many(cr<"0-9A-Fa-f_">)>) |
                 (lit<"0"> + cr<"bByY"> + BasedFloat<BinMantissa>) |
                 (lit<"0"> + cr<"oOqQ"> + BasedFloat<OctMantissa>)> {};

  struct STRING : terminal<as<detail::unquote>(
                      (lit<"\""> + many(cr<R"(^")">) + lit<"\"">) |
                      (lit<"'"> + many(cr<"^'">) + lit<"'">))> {};

  // Instruction names are open; ISA and macro resolution belong to the runtime.
  static constexpr auto Mnemonic = ref<NAME>;

  static constexpr auto RegisterName = ikw<
      "al", "ah", "ax", "eax", "rax", "bl", "bh", "bx", "ebx", "rbx", "cl",
      "ch", "cx", "ecx", "rcx", "dl", "dh", "dx", "edx", "rdx", "spl", "sp",
      "esp", "rsp", "bpl", "bp", "ebp", "rbp", "sil", "si", "esi", "rsi", "dil",
      "di", "edi", "rdi", "r8b", "r9b", "r10b", "r11b", "r12b", "r13b", "r14b",
      "r15b", "r8w", "r9w", "r10w", "r11w", "r12w", "r13w", "r14w", "r15w",
      "r8d", "r9d", "r10d", "r11d", "r12d", "r13d", "r14d", "r15d", "r8", "r9",
      "r10", "r11", "r12", "r13", "r14", "r15", "ip", "eip", "rip", "es", "cs",
      "ss", "ds", "fs", "gs", "segr6", "segr7", "cr0", "cr1", "cr2", "cr3",
      "cr4", "cr5", "cr6", "cr7", "cr8", "cr9", "cr10", "cr11", "cr12", "cr13",
      "cr14", "cr15", "dr0", "dr1", "dr2", "dr3", "dr4", "dr5", "dr6", "dr7",
      "dr8", "dr9", "dr10", "dr11", "dr12", "dr13", "dr14", "dr15", "tr0",
      "tr1", "tr2", "tr3", "tr4", "tr5", "tr6", "tr7", "st0", "st1", "st2",
      "st3", "st4", "st5", "st6", "st7", "mm0", "mm1", "mm2", "mm3", "mm4",
      "mm5", "mm6", "mm7", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5",
      "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13",
      "xmm14", "xmm15", "xmm16", "xmm17", "xmm18", "xmm19", "xmm20", "xmm21",
      "xmm22", "xmm23", "xmm24", "xmm25", "xmm26", "xmm27", "xmm28", "xmm29",
      "xmm30", "xmm31", "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6",
      "ymm7", "ymm8", "ymm9", "ymm10", "ymm11", "ymm12", "ymm13", "ymm14",
      "ymm15", "ymm16", "ymm17", "ymm18", "ymm19", "ymm20", "ymm21", "ymm22",
      "ymm23", "ymm24", "ymm25", "ymm26", "ymm27", "ymm28", "ymm29", "ymm30",
      "ymm31", "zmm0", "zmm1", "zmm2", "zmm3", "zmm4", "zmm5", "zmm6", "zmm7",
      "zmm8", "zmm9", "zmm10", "zmm11", "zmm12", "zmm13", "zmm14", "zmm15",
      "zmm16", "zmm17", "zmm18", "zmm19", "zmm20", "zmm21", "zmm22", "zmm23",
      "zmm24", "zmm25", "zmm26", "zmm27", "zmm28", "zmm29", "zmm30", "zmm31",
      "tmm0", "tmm1", "tmm2", "tmm3", "tmm4", "tmm5", "tmm6", "tmm7", "k0",
      "k1", "k2", "k3", "k4", "k5", "k6", "k7", "bnd0", "bnd1", "bnd2", "bnd3">;

  static constexpr auto SizeKw =
      ikw<"byte", "word", "dword", "qword", "tword", "oword", "yword", "zword">;

  static constexpr auto DxKw =
      ikw<"db", "dw", "dd", "dq", "dt", "do", "dy", "dz">;

  static constexpr auto ResxKw =
      ikw<"resb", "resw", "resd", "resq", "rest", "reso", "resy", "resz">;

  struct Expression;
  struct Value;

  struct IntegerLiteral : rule<assign<&ast::IntegerLit::text>(
                              ref<DECIMAL_INTEGER> | ref<OCT_INTEGER> |
                              ref<HEX_INTEGER> | ref<BIN_INTEGER>)> {};

  struct FloatLiteral : rule<assign<&ast::FloatLit::text>(ref<FLOAT_NUMBER>)> {
  };

  struct StringLiteral : rule<assign<&ast::StringLit::value>(ref<STRING>)> {};

  struct NameRef : rule<assign<&ast::NameRef::name>(ref<NAME>)> {};

  struct RegisterRef : rule<assign<&ast::RegisterRef::name>(RegisterName)> {};

  // A plain expression, or `?`, the reserve-with-no-value marker: a lone `?`
  // is the marker here, though it spells a name elsewhere.
  struct Atom : rule<create<ast::QuestionLit>(lit<"?">) | ref<Expression>> {};

  // A primary expression: a unary op recursing on itself, a
  // parenthesised expression, or one of the five leaf shapes. A qualified
  // name (`reg:name` or, broadened here, `reg:reg`) is its own alternative
  // rather than an optional prefix on the bare cases, so a plain register or
  // name is not wrapped for nothing.
  struct Primary
      : rule<(assign<&ast::UnaryExpr::op>(lit<"+"> | lit<"-"> | lit<"~"> |
                                          lit<"!">) +
              assign<&ast::UnaryExpr::operand>(ref<Primary>))  //
             | (lit<"("> + ref<Expression> + lit<")">)         //
             | ref<IntegerLiteral>                             //
             | (assign<&ast::QualifiedName::segment>(RegisterName) + lit<":"> +
                assign<&ast::QualifiedName::target>(ref<RegisterRef> |
                                                    ref<NameRef>))  //
             | ref<RegisterRef>                                     //
             | ref<NameRef>                                         //
             | ref<StringLiteral>                                   //
             | ref<FloatLiteral>                                    //
             | create<ast::DollarExpr>(
                   flag<&ast::DollarExpr::section>(lit<"$$">) | lit<"$">)> {};

  // The ten binary levels of the expression ladder, tightest to loosest.
  // `>=` is added to the comparison level, and boolean XOR (`^^`) is wired
  // into the ladder between boolean AND and boolean OR: both operators are
  // in the language but not in its parser rules.
  static constexpr auto OpMul =
      lit<"*"> | lit<"//"> | lit<"/"> | lit<"%%"> | lit<"%">;
  static constexpr auto OpAdd = lit<"+"> | lit<"-">;
  static constexpr auto OpShift =
      lit<"<<<"> | lit<"<<"> | lit<">>>"> | lit<">>">;
  static constexpr auto OpAnd = lit<"&">;
  static constexpr auto OpXor = lit<"^">;
  static constexpr auto OpOr = lit<"|">;
  static constexpr auto OpCompare = lit<"<=>"> | lit<"<="> | lit<">="> |
                                    lit<"<"> | lit<">"> | lit<"=="> | lit<"="> |
                                    lit<"!="> | lit<"<>">;
  static constexpr auto OpBoolAnd = lit<"&&">;
  static constexpr auto OpBoolXor = lit<"^^">;
  static constexpr auto OpBoolOr = lit<"||">;

  struct BinaryLadder : infix<Primary, ast::BinaryExpr,
                              levels(left(OpMul),      //
                                     left(OpAdd),      //
                                     left(OpShift),    //
                                     left(OpAnd),      //
                                     left(OpXor),      //
                                     left(OpOr),       //
                                     left(OpCompare),  //
                                     left(OpBoolAnd),  //
                                     left(OpBoolXor),  //
                                     left(OpBoolOr))> {};

  // Both ternary branches are expressions and preserve nested conditionals.
  struct Expression
      : rule<(assign<&ast::ConditionalExpr::cond>(ref<BinaryLadder>) +
              lit<"?"> + assign<&ast::ConditionalExpr::then_>(ref<Expression>) +
              lit<":"> +
              assign<&ast::ConditionalExpr::else_>(ref<Expression>))  //
             | ref<BinaryLadder>> {};

  // The size-wrap and list-of-values shapes on top of Atom/Expression:
  // `size value`, `dup(...)`, and `%(...)`.
  static constexpr auto ParList =
      lit<"("> + some(append<&ast::ValueList::items>(ref<Value>), lit<",">) +
      lit<")">;

  struct ValueList
      : rule<(assign<&ast::ValueList::dupCount>(ref<Expression>) + ikw<"dup"> +
              option(assign<&ast::ValueList::size>(SizeKw)) +
              option(flag<&ast::ValueList::percent>(lit<"%">)) + ParList)  //
             | (flag<&ast::ValueList::percent>(lit<"%">) + ParList)        //
             | (assign<&ast::ValueList::size>(SizeKw) +
                option(flag<&ast::ValueList::percent>(lit<"%">)) + ParList)> {};

  struct Value : rule<(assign<&ast::Value::size>(SizeKw) +
                       assign<&ast::Value::inner>(ref<Value>))     //
                      | assign<&ast::Value::list>(ref<ValueList>)  //
                      | assign<&ast::Value::atom>(ref<Atom>)> {};

  // An operand's non-bracket forms are all subsets of Expression, so they
  // collapse to one shape here.
  struct Operand
      : rule<option(flag<&ast::Operand::strict>(ikw<"strict">)) +
             option(assign<&ast::Operand::size>(SizeKw)) +
             ((lit<"["> +
               some(append<&ast::Operand::memory>(ref<Expression>), lit<",">) +
               lit<"]">)  //
              | assign<&ast::Operand::value>(ref<Expression>))> {};

  static constexpr auto TimesPrefix =
      option(ikw<"times"> + assign<&ast::Repeatable::times>(ref<Expression>));

  struct InstructionRule
      : rule<TimesPrefix + assign<&ast::Instruction::mnemonic>(Mnemonic) +
             many(append<&ast::Instruction::operands>(ref<Operand>),
                  lit<",">)> {};

  struct MacroParam : rule<ref<StringLiteral> | ref<NameRef> |
                           ref<IntegerLiteral> | ref<FloatLiteral>> {};

  // A size word or `strict` with no operand after it is a name.
  struct MacroWord : rule<assign<&ast::NameRef::name>(SizeKw | ikw<"strict">)> {
  };

  static constexpr auto MacroArg =
      append<&ast::MacroCall::args>(ref<MacroParam>);
  static constexpr auto MacroWordArg =
      append<&ast::MacroCall::args>(ref<MacroWord>);

  // `foo a, b` and `foo (a)` are read as an instruction. Only a macro takes
  // `foo ()`, `foo (a, b)` or a size word alone, as in `foo a, byte`.
  struct MacroCall
      : rule<TimesPrefix + assign<&ast::MacroCall::name>(ref<NAME>) +
             ((lit<"("> + option(MacroArg + some(lit<","> + MacroArg)) +
               lit<")">) |
              (some(MacroArg + lit<",">) + MacroWordArg +
               many(lit<","> + (MacroArg | MacroWordArg))))> {};

  struct DataDecl
      : rule<TimesPrefix + option(assign<&ast::DataDecl::label>(ref<NAME>)) +
             assign<&ast::DataDecl::kind>(DxKw) +
             some(append<&ast::DataDecl::values>(ref<Value>), lit<",">)> {};

  struct ReserveDecl
      : rule<TimesPrefix + option(assign<&ast::ReserveDecl::label>(ref<NAME>)) +
             assign<&ast::ReserveDecl::kind>(ResxKw) +
             assign<&ast::ReserveDecl::count>(ref<Expression>)> {};

  struct IncbinDecl
      : rule<TimesPrefix + option(assign<&ast::IncbinDecl::label>(ref<NAME>)) +
             ikw<"incbin"> +
             some(append<&ast::IncbinDecl::args>(ref<Atom>), lit<",">)> {};

  struct EquDecl
      : rule<TimesPrefix + option(assign<&ast::EquDecl::label>(ref<NAME>)) +
             ikw<"equ"> + assign<&ast::EquDecl::value>(ref<Expression>)> {};

  // Every directive shape feeds the same ast::Directive; `kind` says which,
  // `names`/`values` collect the sub-clauses positionally rather than one
  // field per clause.
  static constexpr auto SectionAttribute =
      ikw<"private", "public", "common", "stack">;
  static constexpr auto SectionType =
      ikw<"code", "text", "data", "bss", "rdata", "info", "mixed", "zerofill",
          "no_dead_strip", "live_support", "strip_static_syms", "debug">;
  static constexpr auto SectionDesignation =
      ikw<"progbits", "nobits", "note", "preinit_array", "init_array",
          "fini_array">;
  static constexpr auto SectionAllocation = ikw<"alloc", "noalloc">;
  static constexpr auto SectionExecution = ikw<"exec", "noexec">;
  static constexpr auto SectionWriting = ikw<"write", "nowrite">;
  static constexpr auto GlobalTypeKw = ikw<"function", "data", "object">;
  static constexpr auto VisibilityKw =
      ikw<"default", "internal", "hidden", "protected">;
  static constexpr auto BindingKw = ikw<"weak", "strong">;
  static constexpr auto FloatParamsKw =
      ikw<"daz", "nodaz", "near", "up", "down", "zero", "default">;
  static constexpr auto WarningStateKw = lit<"+"> | lit<"-"> | lit<"*">;
  static constexpr auto MapTypeKw =
      ikw<"all", "brief", "sections", "segments", "symbols">;

  static constexpr auto SectionParams =
      append<&ast::Directive::names>(ref<NAME>) +
      option(append<&ast::Directive::names>(SectionAttribute)) +
      option(append<&ast::Directive::names>(SectionType)) +
      option(ikw<"class"> + lit<"="> +
             append<&ast::Directive::names>(ref<NAME>)) +
      option(ikw<"overlay"> + lit<"="> +
             append<&ast::Directive::names>(ref<NAME>)) +
      option(append<&ast::Directive::names>(SectionDesignation)) +
      option(append<&ast::Directive::names>(SectionAllocation)) +
      option(append<&ast::Directive::names>(SectionExecution)) +
      option(append<&ast::Directive::names>(SectionWriting)) +
      option(ikw<"vstart"> + lit<"="> +
             append<&ast::Directive::values>(ref<IntegerLiteral>)) +
      option(ikw<"follows", "vfollows"> + lit<"="> +
             append<&ast::Directive::names>(ref<NAME>)) +
      option(append<&ast::Directive::names>(ikw<"use16", "use32">)) +
      option(append<&ast::Directive::names>(ikw<"flat">)) +
      option((ikw<"absolute"> + lit<"="> +
              append<&ast::Directive::values>(ref<IntegerLiteral>)) |
             (ikw<"align", "start"> + lit<"="> +
              append<&ast::Directive::values>(ref<IntegerLiteral>)) |
             append<&ast::Directive::names>(ikw<"pointer">)) +
      option(ikw<"comdat"> + lit<"="> +
             append<&ast::Directive::values>(ref<IntegerLiteral>) + lit<":"> +
             append<&ast::Directive::names>(ref<NAME>)) +
      option(append<&ast::Directive::names>(ikw<"tls">));

  static constexpr auto WrtClause =
      option(append<&ast::Directive::names>(ref<NAME>)) + ikw<"wrt"> +
      append<&ast::Directive::names>(ref<NAME>) +
      option(lit<":"> + append<&ast::Directive::values>(ref<IntegerLiteral>));

  static constexpr auto ExternParams =
      some(append<&ast::Directive::names>(ref<NAME>) +
               option(lit<":"> + (WrtClause |
                                  append<&ast::Directive::names>(ikw<"weak">))),
           lit<",">);

  static constexpr auto GlobalParams =
      some(append<&ast::Directive::names>(ref<NAME>) +
               option(lit<":"> + append<&ast::Directive::names>(GlobalTypeKw)) +
               option(append<&ast::Directive::names>(VisibilityKw)) +
               option(append<&ast::Directive::names>(BindingKw)) +
               option(append<&ast::Directive::values>(ref<Expression>)),
           lit<",">);

  static constexpr auto CommonParams =
      append<&ast::Directive::names>(ref<NAME>) +
      some(append<&ast::Directive::values>(ref<IntegerLiteral>) +
           option(lit<":"> +
                  (append<&ast::Directive::names>(ikw<"near", "far">) |
                   WrtClause |
                   append<&ast::Directive::values>(ref<IntegerLiteral>)))) +
      option(append<&ast::Directive::values>(ref<IntegerLiteral>));

  static constexpr auto ExportParams =
      append<&ast::Directive::names>(ref<NAME>) +
      option(append<&ast::Directive::names>(ref<NAME>)) +
      many(append<&ast::Directive::names>(ikw<"resident", "nodata">) |
           (ikw<"parm"> + lit<"="> +
            append<&ast::Directive::values>(ref<IntegerLiteral>)) |
           append<&ast::Directive::values>(ref<IntegerLiteral>));

  struct Directive
      : rule<(assign<&ast::Directive::kind>(ikw<"bits">) +
              append<&ast::Directive::values>(ref<IntegerLiteral>))  //
             | assign<&ast::Directive::kind>(ikw<"use16">)           //
             | assign<&ast::Directive::kind>(ikw<"use32">)           //
             | (assign<&ast::Directive::kind>(ikw<"default">) +
                append<&ast::Directive::names>(
                    ikw<"rel", "abs", "bnd", "nobnd">))  //
             | (assign<&ast::Directive::kind>(ikw<"section", "segment">) +
                SectionParams)  //
             | (assign<&ast::Directive::kind>(ikw<"absolute">) +
                (append<&ast::Directive::values>(ref<IntegerLiteral>) |
                 append<&ast::Directive::names>(ref<NAME>)))  //
             | (assign<&ast::Directive::kind>(ikw<"extern", "required">) +
                ExternParams)                                                 //
             | (assign<&ast::Directive::kind>(ikw<"global">) + GlobalParams)  //
             | (assign<&ast::Directive::kind>(ikw<"common">) + CommonParams)  //
             | (assign<&ast::Directive::kind>(ikw<"static">) +
                append<&ast::Directive::names>(ref<NAME>))  //
             | (assign<&ast::Directive::kind>(ikw<"cpu">) +
                (append<&ast::Directive::values>(ref<IntegerLiteral>) |
                 append<&ast::Directive::names>(ref<NAME>)))  //
             | (assign<&ast::Directive::kind>(ikw<"float">) +
                append<&ast::Directive::names>(FloatParamsKw))  //
             | (lit<"["> +
                ((assign<&ast::Directive::kind>(ikw<"warning">) +
                  option(append<&ast::Directive::names>(WarningStateKw)) +
                  (append<&ast::Directive::names>(ref<WARNING_NAME>) |
                   append<&ast::Directive::names>(ref<NAME>) |
                   append<&ast::Directive::names>(ikw<"push", "pop">)))  //
                 | (assign<&ast::Directive::kind>(ikw<"map">) +
                    append<&ast::Directive::names>(MapTypeKw) +
                    append<&ast::Directive::names>(ref<NAME>))) +
                lit<"]">)  //
             | (assign<&ast::Directive::kind>(ikw<"org">) +
                append<&ast::Directive::values>(ref<IntegerLiteral>))  //
             | (((assign<&ast::Directive::kind>(ikw<"group">) +
                  append<&ast::Directive::names>(ref<NAME>) +
                  append<&ast::Directive::names>(ref<NAME>)) |
                 assign<&ast::Directive::kind>(ikw<"import">)) +
                some(append<&ast::Directive::names>(ref<NAME>)))              //
             | assign<&ast::Directive::kind>(ikw<"uppercase">)                //
             | (assign<&ast::Directive::kind>(ikw<"export">) + ExportParams)  //
             | (assign<&ast::Directive::kind>(ikw<"safeseh">) +
                append<&ast::Directive::names>(ref<NAME>))  //
             | (assign<&ast::Directive::kind>(ikw<"osabi">) +
                append<&ast::Directive::values>(ref<IntegerLiteral>))> {};

  static constexpr auto LineStatement = assign<&ast::Line::stmt>(
      ref<Directive> | (lit<"["> + ref<Directive> + lit<"]">) | ref<DataDecl> |
      ref<ReserveDecl> | ref<IncbinDecl> | ref<EquDecl> | ref<InstructionRule> |
      ref<MacroCall>);

  struct Line : rule<create<ast::Line>((((assign<&ast::Line::label>(ref<NAME>) +
                                          lit<":"> + option(LineStatement)) |
                                         LineStatement) +
                                        (ref<EOL> | eof)) |
                                       ref<EOL>)> {};

  struct Program : rule<many(append<&ast::Program::lines>(ref<Line>))> {};

  using entry = Program;
  using ignored = list<WS, COMMENT, PREPROC, MACROBLOCK>;
};

}  // namespace nasm
