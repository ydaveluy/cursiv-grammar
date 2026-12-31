// The SHARC language: its grammar. SHARC is SIMD/DSP assembly: register-file
// instruction payloads retain token boundaries. Value expressions,
// declarations and directives have structured AST nodes.
#pragma once

#include <span>
#include <string>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "sharc/ast.hpp"

namespace sharc {

// Preserve token boundaries in instruction payloads. Data rules otherwise
// concatenate adjacent keywords into spellings such as IFEQJUMPtarget.
inline constexpr auto instruction_text =
    [](std::span<const std::string_view> parts) {
      std::size_t size = parts.empty() ? 0 : parts.size() - 1;
      for (const auto part : parts) size += part.size();
      std::string out;
      out.reserve(size);
      for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i) out += ' ';
        out += parts[i];
      }
      return out;
    };

struct Sharc : cursiv::GrammarSpec {
  static constexpr auto word_boundary = cr<"a-zA-Z0-9_.$">;

  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct SL_COMMENT : terminal<lit<"//"> + many(cr<R"(^\r\n)">) + option(eol)> {
  };
  struct ML_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};

  struct ID;

  static constexpr auto HexDigit = cr<"0-9a-fA-F">;
  static constexpr auto HexPrefix = lit<"0x"> | lit<"0X">;
  static constexpr auto Exponent = cr<"eE"> + option(cr<"+-">) + some(d);

  struct NUM : terminal<(cr<"bB"> + lit<"#"> + some(cr<"01">)) |
                        (HexPrefix + some(HexDigit)) |
                        (((some(d) + lit<"."> + many(d) + option(Exponent)) |
                          (lit<"."> + some(d) + option(Exponent)) |
                          (some(d) + Exponent) | some(d)) +
                         option(cr<"rR">))> {};

  struct STRING
      : terminal<lit<"\""> + many((lit<"\\"> + any) | cr<R"(^"\\\r\n)">) +
                 lit<"\"">> {};

  struct CHARLIT
      : terminal<lit<"'"> + ((lit<"\\"> + any) | cr<R"(^'\\\r\n)">)+lit<"'">> {
  };

  // Forward declarations: value expressions and statement bodies recurse
  // into each other and into themselves.
  struct Atom;
  struct ValueExpr;

  struct Statement;
  struct Declaration;

  // ==================== value expressions ====================
  static constexpr auto MultiplyOp = as<ast::Operator::multiply>(lit<"*">) |
                                     as<ast::Operator::divide>(lit<"/">) |
                                     as<ast::Operator::modulo>(lit<"%">);
  static constexpr auto AddOp =
      as<ast::Operator::add>(lit<"+">) | as<ast::Operator::subtract>(lit<"-">);
  static constexpr auto ShiftOp = as<ast::Operator::shift_left>(lit<"<<">) |
                                  as<ast::Operator::shift_right>(lit<">>">);
  static constexpr auto AndOp = as<ast::Operator::bit_and>(lit<"&">);
  static constexpr auto OrOp = as<ast::Operator::bit_or>(lit<"|">);
  static constexpr auto XorOp = as<ast::Operator::bit_xor>(lit<"^">);
  static constexpr auto ValueOperator =
      MultiplyOp | AddOp | ShiftOp | AndOp | OrOp | XorOp;

  struct ValueExprText;
  struct Factor : rule<ref<Atom> | (lit<"("> + ref<ValueExpr> + lit<")">)> {};
  struct Term : rule<(lit<"-"> + assign<&ast::UnaryMinus::operand>(ref<Term>)) |
                     (lit<"~"> + assign<&ast::BitNot::operand>(ref<Term>)) |
                     ref<Factor>> {};
  struct ValueExpr : infix<Term, ast::BinaryExpr,
                           levels(left(MultiplyOp), left(AddOp), left(ShiftOp),
                                  left(AndOp), left(OrOp), left(XorOp))> {};

  struct NumberLit : rule<assign<&ast::NumberLit::value>(ref<NUM>)> {};

  struct NameRef : rule<assign<&ast::NameRef::name>(ref<ID>)> {};

  struct AddrOf : rule<(lit<"@"> + assign<&ast::AddrOf::name>(ref<ID>)) |
                       (ikw<"ADDRESS"> + lit<"("> +
                        assign<&ast::AddrOf::name>(ref<ID>) + lit<")">)> {};

  struct LengthOf : rule<ikw<"length"> + lit<"("> +
                         assign<&ast::LengthOf::name>(ref<ID>) + lit<")">> {};

  struct VarAddr : rule<ref<AddrOf> | ref<LengthOf>> {};

  struct Atom : rule<ref<NumberLit> | ref<VarAddr> | ref<NameRef>> {};

  struct StringLit : rule<assign<&ast::StringLit::value>(ref<STRING>)> {};

  struct CharLit : rule<assign<&ast::CharLit::value>(ref<CHARLIT>)> {};

  struct InitExpr : rule<ref<ValueExpr> | ref<CharLit>> {};

  // Instruction expression syntax needs no expression AST; every operator
  // still consumes the same token sequence as its structured counterpart.
  struct AtomText : rule<as<instruction_text>(ref<NUM> | (lit<"@"> + ref<ID>) |
                                              (ikw<"length", "address"> +
                                               lit<"("> + ref<ID> + lit<")">) |
                                              ref<ID>)> {};
  struct FactorText
      : rule<as<instruction_text>(
            ref<AtomText> | (lit<"("> + ref<ValueExprText> + lit<")">))> {};
  struct TermText : rule<as<instruction_text>((cr<"-~"> + ref<TermText>) |
                                              ref<FactorText>)> {};
  struct ValueExprText
      : rule<as<instruction_text>(some(ref<TermText>, ValueOperator))> {};
  static constexpr auto ValueSkip = ref<ValueExprText>;
  static constexpr auto AtomSkip = ref<AtomText>;

  // ==================== registers ====================
  static constexpr auto RReg =
      ikw<"r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10",
          "r11", "r12", "r13", "r14", "r15">;
  static constexpr auto FReg =
      ikw<"f0", "f1", "f2", "f3", "f4", "f5", "f6", "f7", "f8", "f9", "f10",
          "f11", "f12", "f13", "f14", "f15">;
  static constexpr auto BReg =
      ikw<"b0", "b1", "b2", "b3", "b4", "b5", "b6", "b7", "b8", "b9", "b10",
          "b11", "b12", "b13", "b14", "b15">;
  static constexpr auto LReg =
      ikw<"l0", "l1", "l2", "l3", "l4", "l5", "l6", "l7", "l8", "l9", "l10",
          "l11", "l12", "l13", "l14", "l15">;
  static constexpr auto IA =
      ikw<"i0", "i1", "i2", "i3", "i4", "i5", "i6", "i7">;
  static constexpr auto IC =
      ikw<"i8", "i9", "i10", "i11", "i12", "i13", "i14", "i15">;
  static constexpr auto MB =
      ikw<"m0", "m1", "m2", "m3", "m4", "m5", "m6", "m7">;
  static constexpr auto MD =
      ikw<"m8", "m9", "m10", "m11", "m12", "m13", "m14", "m15">;
  static constexpr auto SReg = ikw<"mode1", "mode2", "irptl", "imask", "imaskp",
                                   "astat", "stky", "ustat1", "ustat2">;
  static constexpr auto IReg = IA | IC;
  static constexpr auto MReg = MB | MD;
  static constexpr auto DagReg = IReg | MReg | BReg | LReg;
  static constexpr auto DReg = RReg | FReg;
  static constexpr auto UReg2 =
      DReg |
      ikw<"pc", "pcstk", "pcstkp", "faddr", "daddr", "laddr", "curlcntr"> |
      DagReg | ikw<"px1", "px2", "px", "tperiod", "tcount"> | SReg;
  static constexpr auto UReg = UReg2 | ikw<"lcntr">;
  static constexpr auto MRF = ikw<"mr0f", "mr1f", "mr2f">;
  static constexpr auto MRB = ikw<"mr0b", "mr1b", "mr2b">;
  static constexpr auto MR = ikw<"mrb", "mrf">;
  // VisualDSP++ 5.0 assembler Table 1-11; suspect printed cells are
  // kept out of this set. C-struct field names need a separate identifier.
  static constexpr auto ReservedWord =
      UReg | MRF | MRB | MR |
      ikw<".align", ".compress", ".elif", ".else", ".endif", ".extern", ".file",
          ".file_attr", ".forcecompress", ".global", ".if", ".import",
          ".leftmargin", ".list", ".list_data", ".list_datfile", ".list_deftab",
          ".list_loctab", ".list_wrapdata", ".newpage", ".nocompress",
          ".nolist_data", ".nolist_datfile", ".nolist_wrapdata", ".pagelength",
          ".pagewidth", ".precision", ".previous", ".round_minus",
          ".round_nearest", ".round_plus", ".round_zero", ".section", ".struct",
          ".var", ".weak", "abs", "acs", "act", "address", "and", "ashift",
          "av", "bb", "bclr", "bf", "bit", "bitrev", "bm", "bset", "btgl",
          "btsts", "by", "ca", "cache", "call", "ch", "ci", "cjump", "cl",
          "clip", "comp", "copysign", "cos", "db", "dec", "def", "dim", "dm",
          "dma1e", "dma1s", "dma2e", "dma2s", "dmabank1", "dmabank2",
          "dmabank3", "dmadr", "dmawait", "do", "dovl", "eb", "ece", "ef",
          "else", "emuclk", "emuclk2", "emuidle", "emun", "endef", "eos", "eq",
          "ex", "exp", "exp2", "fdep", "fext", "file", "fix", "flag0_in",
          "flag1_in", "flag2_in", "flag3_in", "float", "flush", "fmerg",
          "forever", "fpack", "fractional", "fta", "ftb", "ftc", "funpack",
          "gcc_compiled", "ge", "gt", "idle16", "if", "inc", "jump", "la",
          "lce", "le", "lefto", "leftz", "length", "line", "ln", "load", "log2",
          "logb", "loop", "lr", "lshift", "lt", "mant", "max", "mbm", "min",
          "mod", "modify", "ms", "mv", "ne", "nofz", "nop", "nopspecial", "not",
          "nu", "nw", "offsetof", "or", "p20", "p32", "p40", "pack", "page",
          "pm", "pmadr", "pmbank1", "pmdae", "pmdas", "pop", "povl1", "psa1e",
          "psa1s", "psa2e", "psa3e", "psa3s", "psa4e", "psa4s", "push", "read",
          "recips", "retain_name", "rframe", "rnd", "rot", "rs", "rsqrts",
          "rti", "rts", "scalb", "scl", "se", "set", "sf", "sin", "size",
          "sizeof", "sqr", "sr", "ssf", "ssfr", "ssi", "ssir", "st", "step",
          "struct", "sts", "suf", "sufr", "sv", "sw", "sz", "tag", "tf", "tgl",
          "trap", "true", "trunc", "tst", "type", "uf", "ui", "unpack", "until",
          "ur", "usf", "usfr", "usi", "usir", "uuf", "uufr", "uuir", "val",
          "with", "xor", "__adi__", "__date__", "__file__", "__lastsuffix__",
          "__line__", "__normal_word_code__", "__short_word_code__",
          "__time__">;

  // Exact words are reserved in every symbol position; keyword boundaries
  // keep r1_name, r1.local and r1$foo as identifiers. Dot-digit runs stay NUM.
  struct ID
      : terminal<!ReservedWord +
                 ((cr<"a-zA-Z_"> + many(cr<"a-zA-Z_.$0-9">)) |
                  (lit<"."> + cr<"a-zA-Z_.$"> + many(cr<"a-zA-Z_.$0-9">)))> {};

  static constexpr auto AddOrSub = lit<"+"> | lit<"-">;

  static constexpr auto Condition =
      ikw<"eq", "lt", "le", "ac", "av", "mv", "ms", "sv", "sz", "flag0_in",
          "flag1_in", "flag2_in", "flag3_in", "tf", "bm", "lce"> |
      (ikw<"not"> + ikw<"lce">) | ikw<"ne", "ge", "gt"> |
      (ikw<"not"> + ikw<"ac">) | (ikw<"not"> + ikw<"av">) |
      (ikw<"not"> + ikw<"mv">) | (ikw<"not"> + ikw<"ms">) |
      (ikw<"not"> + ikw<"sv">) | (ikw<"not"> + ikw<"sz">) |
      (ikw<"not"> + ikw<"flag0_in">) | (ikw<"not"> + ikw<"flag1_in">) |
      (ikw<"not"> + ikw<"flag2_in">) | (ikw<"not"> + ikw<"flag3_in">) |
      (ikw<"not"> + ikw<"tf">) | ikw<"nbm", "forever", "true">;

  // ==================== memory addressing ====================
  static constexpr auto MemIaMb = lit<"("> + IA + lit<","> + MB + lit<")">;
  static constexpr auto MemIcMd = lit<"("> + IC + lit<","> + MD + lit<")">;
  static constexpr auto MemMdIc = lit<"("> + MD + lit<","> + IC + lit<")">;
  static constexpr auto MemMbIa = lit<"("> + MB + lit<","> + IA + lit<")">;
  static constexpr auto MemIaInt =
      lit<"("> + IA + lit<","> + ValueSkip + lit<")">;
  static constexpr auto MemIcInt =
      lit<"("> + IC + lit<","> + ValueSkip + lit<")">;
  static constexpr auto MemIntIa =
      lit<"("> + ValueSkip + lit<","> + IA + lit<")">;
  static constexpr auto MemIntIc =
      lit<"("> + ValueSkip + lit<","> + IC + lit<")">;
  static constexpr auto MemInt = lit<"("> + ValueSkip + lit<")">;

  static constexpr auto MemDmIaMb = ikw<"dm"> + MemIaMb;
  static constexpr auto MemPmIcMd = ikw<"pm"> + MemIcMd;
  static constexpr auto MemDmMbIa = ikw<"dm"> + MemMbIa;
  static constexpr auto MemPmMdIc = ikw<"pm"> + MemMdIc;
  static constexpr auto MemDmIaInt = ikw<"dm"> + MemIaInt;
  static constexpr auto MemPmIcInt = ikw<"pm"> + MemIcInt;
  static constexpr auto MemDmIntIa = ikw<"dm"> + MemIntIa;
  static constexpr auto MemPmIntIc = ikw<"pm"> + MemIntIc;
  static constexpr auto MemDmInt = ikw<"dm"> + MemInt;
  static constexpr auto MemPmInt = ikw<"pm"> + MemInt;

  // ==================== compute ====================
  static constexpr auto RExp =
      (RReg + AddOrSub + RReg) |
      (RReg + lit<"+"> + RReg + lit<"+"> + ikw<"ci">) |
      (RReg + lit<"-"> + RReg + lit<"+"> + ikw<"ci"> + lit<"-"> + ref<NUM>) |
      (lit<"("> + RReg + lit<"+"> + RReg + lit<")"> + lit<"/"> + ref<NUM>) |
      (RReg + lit<"+"> + ikw<"ci">) |
      (RReg + lit<"+"> + ikw<"ci"> + lit<"-"> + ref<NUM>) |
      (RReg + lit<"+"> + ref<NUM>) | (RReg + lit<"-"> + ref<NUM>) |
      (lit<"-"> + RReg) | (ikw<"abs"> + RReg) | (ikw<"pass"> + RReg) |
      (RReg + ikw<"and"> + RReg) | (RReg + ikw<"or"> + RReg) |
      (RReg + ikw<"xor"> + RReg) | (ikw<"not"> + RReg) |
      (ikw<"min"> + lit<"("> + RReg + lit<","> + RReg + lit<")">) |
      (ikw<"max"> + lit<"("> + RReg + lit<","> + RReg + lit<")">) |
      (ikw<"clip"> + RReg + ikw<"by"> + RReg) | (ikw<"mant"> + FReg) |
      (ikw<"logb"> + FReg) | (ikw<"fix"> + FReg + option(ikw<"by"> + RReg)) |
      (ikw<"trunc"> + FReg + option(ikw<"by"> + RReg));

  static constexpr auto FixpointAluOp =
      (RReg + lit<"="> + RExp) |
      (ikw<"comp"> + lit<"("> + RReg + lit<","> + RReg + lit<")">);

  static constexpr auto FExp =
      (FReg + lit<"+"> + FReg) | (FReg + lit<"-"> + FReg) |
      (ikw<"abs"> + lit<"("> + FReg + lit<"+"> + FReg + lit<")">) |
      (ikw<"abs"> + lit<"("> + FReg + lit<"-"> + FReg + lit<")">) |
      (lit<"("> + FReg + lit<"+"> + FReg + lit<")"> + lit<"/"> + ref<NUM>) |
      (lit<"-"> + FReg) | (ikw<"abs"> + FReg) | (ikw<"pass"> + FReg) |
      (ikw<"rnd"> + FReg) | (ikw<"scalb"> + FReg + ikw<"by"> + RReg) |
      (ikw<"float"> + RReg + option(ikw<"by"> + RReg)) |
      (ikw<"recips"> + FReg) | (ikw<"rsqrts"> + FReg) |
      (FReg + ikw<"copysign"> + FReg) |
      (ikw<"min"> + lit<"("> + FReg + lit<","> + FReg + lit<")">) |
      (ikw<"max"> + lit<"("> + FReg + lit<","> + FReg + lit<")">) |
      (ikw<"clip"> + FReg + ikw<"by"> + FReg) | (FReg + lit<"*"> + FReg);

  static constexpr auto FloatingAluOp =
      (FReg + lit<"="> + FExp) |
      (ikw<"comp"> + lit<"("> + FReg + lit<","> + FReg + lit<")">);

  static constexpr auto MultiMod1_ =
      lit<"("> + ikw<"si", "ui", "sf", "uf"> + lit<")">;
  static constexpr auto MultiMod2_ =
      lit<"("> +
      ikw<"ssi", "sui", "usi", "uui", "ssf", "suf", "usf", "uuf", "ssfr",
          "sufr", "usfr", "uufr"> +
      lit<")">;
  static constexpr auto MultiR = RReg + lit<"*"> + RReg + option(MultiMod2_);
  static constexpr auto MultiExpR = MultiR | (MR + AddOrSub + MultiR) |
                                    (ikw<"sat"> + MR + option(MultiMod1_)) |
                                    (ikw<"rnd"> + MR + option(MultiMod1_)) | MR;
  static constexpr auto MultiExpMrf =
      MultiR | (ikw<"mrf"> + AddOrSub + MultiR) |
      (ikw<"sat"> + ikw<"mrf"> + option(MultiMod1_)) |
      (ikw<"rnd"> + ikw<"mrf"> + option(MultiMod1_));
  static constexpr auto MultiExpMrb =
      MultiR | (ikw<"mrb"> + AddOrSub + MultiR) |
      (ikw<"sat"> + ikw<"mrb"> + option(MultiMod1_)) |
      (ikw<"rnd"> + ikw<"mrb"> + option(MultiMod1_));

  static constexpr auto MultiOp =
      (RReg + lit<"="> + MultiExpR) | (ikw<"mrf"> + lit<"="> + MultiExpMrf) |
      (ikw<"mrb"> + lit<"="> + MultiExpMrb) | (MR + lit<"="> + ref<NUM>) |
      ((MRF | MRB) + lit<"="> + RReg) | (RReg + lit<"="> + (MRF | MRB));

  static constexpr auto SecOp = RReg | AtomSkip | (lit<"-"> + AtomSkip);
  static constexpr auto BitData = ref<NUM> + lit<":"> + ref<NUM>;
  static constexpr auto SecOp2 = RReg | BitData;

  static constexpr auto ShifterExp =
      (ikw<"lshift"> + RReg + ikw<"by"> + SecOp) |
      (RReg + ikw<"or"> + ikw<"lshift"> + RReg + ikw<"by"> + SecOp) |
      (ikw<"ashift"> + RReg + ikw<"by"> + SecOp) |
      (RReg + ikw<"or"> + ikw<"ashift"> + RReg + ikw<"by"> + SecOp) |
      (ikw<"rot"> + RReg + ikw<"by"> + SecOp) |
      (ikw<"bclr"> + RReg + ikw<"by"> + SecOp) |
      (ikw<"bset"> + RReg + ikw<"by"> + SecOp) |
      (ikw<"btgl"> + RReg + ikw<"by"> + SecOp) |
      (ikw<"fdep"> + RReg + ikw<"by"> + SecOp2 +
       option(lit<"("> + ikw<"se"> + lit<")">)) |
      (ikw<"fext"> + RReg + ikw<"by"> + SecOp2 +
       option(lit<"("> + ikw<"se"> + lit<")">)) |
      (RReg + ikw<"or"> + ikw<"fdep"> + RReg + ikw<"by"> + SecOp2) |
      (ikw<"exp"> + RReg + option(lit<"("> + ikw<"ex"> + lit<")">)) |
      (ikw<"leftz"> + RReg) | (ikw<"lefto"> + RReg) | (ikw<"fpack"> + FReg);

  static constexpr auto ShifterOp = (RReg + lit<"="> + ShifterExp) |
                                    (ikw<"btst"> + RReg + ikw<"by"> + SecOp) |
                                    (FReg + lit<"="> + ikw<"funpack"> + RReg);

  static constexpr auto DualAddR = RReg + lit<"="> + RReg + lit<"+"> + RReg +
                                   lit<","> + RReg + lit<"="> + RReg +
                                   lit<"-"> + RReg;
  static constexpr auto ParallelMulti =
      (MultiOp + some(lit<","> + FixpointAluOp)) |
      (FloatingAluOp + some(lit<","> + FloatingAluOp));
  static constexpr auto DualOp = DualAddR | ParallelMulti;

  // A converted data rule supplies each instruction payload.
  struct ComputeBody
      : rule<as<instruction_text>(DualOp | FixpointAluOp | FloatingAluOp |
                                  MultiOp | ShifterOp)> {};

  struct Compute : rule<assign<&ast::Compute::raw>(ref<ComputeBody>)> {};

  // ==================== moves ====================
  static constexpr auto MovExp1_1 =
      (MemDmIaMb + lit<"="> + DReg) | (DReg + lit<"="> + MemDmIaMb);
  static constexpr auto MovExp1_2 =
      (MemPmIcMd + lit<"="> + DReg) | (DReg + lit<"="> + MemPmIcMd);
  static constexpr auto MovExp1 = MovExp1_1 + lit<","> + MovExp1_2;
  static constexpr auto MovExp3a = (MemDmIaMb | MemPmIcMd) + lit<"="> + UReg;
  static constexpr auto MovExp3b = (MemDmMbIa | MemPmMdIc) + lit<"="> + UReg;
  static constexpr auto MovExp3c = UReg + lit<"="> + (MemDmIaMb | MemPmIcMd);
  static constexpr auto MovExp3d = UReg + lit<"="> + (MemDmMbIa | MemPmMdIc);
  static constexpr auto MovExp4a = (MemDmIaInt | MemPmIcInt) + lit<"="> + DReg;
  static constexpr auto ImmMov15a = (MemDmIntIa | MemPmIntIc) + lit<"="> + UReg;
  static constexpr auto MovExp4b = ImmMov15a;
  static constexpr auto MovExp4c = DReg + lit<"="> + (MemDmIaInt | MemPmIcInt);
  static constexpr auto ImmMov15b = UReg + lit<"="> + (MemDmIntIa | MemPmIntIc);
  static constexpr auto MovExp4d = ImmMov15b;
  static constexpr auto MovExp5 = UReg2 + lit<"="> + UReg;
  static constexpr auto MovExp7 =
      ikw<"modify"> + ((lit<"("> + IA + lit<","> + MB + lit<")">) |
                       (lit<"("> + IC + lit<","> + MD + lit<")">));

  struct ComputeMovExpBody
      : rule<as<instruction_text>(option(ref<ComputeBody> + lit<",">) +
                                  (MovExp1 | MovExp3a | MovExp3b | MovExp3c |
                                   MovExp3d | MovExp4a | MovExp4b | MovExp4c |
                                   MovExp4d | MovExp5 | MovExp7))> {};

  struct ComputeMovExpr
      : rule<assign<&ast::ComputeMovExpr::raw>(ref<ComputeMovExpBody>)> {};

  struct IfComputeMovBody : rule<as<instruction_text>(ikw<"if"> + Condition +
                                                      (ref<ComputeMovExpBody> |
                                                       ref<ComputeBody>))> {};

  struct IfComputeMov
      : rule<assign<&ast::IfComputeMov::raw>(ref<IfComputeMovBody>)> {};

  // ==================== flow control ====================
  static constexpr auto JumpAddrPc =
      lit<"("> + ikw<"pc"> + lit<","> + ValueSkip + lit<")">;
  static constexpr auto JumpAddrInt = ValueSkip;
  static constexpr auto JumpAddrIntOrPc = JumpAddrInt | JumpAddrPc;
  static constexpr auto FlowControl10Frag = MemMdIc | JumpAddrPc;

  static constexpr auto JumpModifier =
      lit<"("> + ((ikw<"db"> + option(lit<","> + ikw<"la", "ci">)) |
                  ikw<"la", "ci">)+lit<")">;
  static constexpr auto JumpModifier2 = lit<"("> + ikw<"db"> + lit<")">;
  static constexpr auto JumpModifier3 =
      lit<"("> +
      ((ikw<"db"> + option(lit<","> + ikw<"lr">)) | ikw<"lr">)+lit<")">;

  static constexpr auto FlowControl8a =
      ikw<"jump"> + JumpAddrInt + option(JumpModifier);
  static constexpr auto FlowControl8b =
      ikw<"call"> + JumpAddrInt + option(JumpModifier2);
  // The jump, call and return forms that a compute may follow.
  static constexpr auto FlowControl9aHead =
      ikw<"jump"> + FlowControl10Frag + option(JumpModifier);
  static constexpr auto FlowControl9bHead =
      ikw<"call"> + FlowControl10Frag + option(JumpModifier2);
  static constexpr auto FlowControl11aHead = ikw<"rts"> + option(JumpModifier3);
  static constexpr auto FlowControl11bHead = ikw<"rti"> + option(JumpModifier2);
  static constexpr auto ComputeTail = option(lit<","> + ref<ComputeBody>);
  static constexpr auto FlowControl9a = FlowControl9aHead + ComputeTail;
  static constexpr auto FlowControl9b = FlowControl9bHead + ComputeTail;
  static constexpr auto FlowControl11a = FlowControl11aHead + ComputeTail;
  static constexpr auto FlowControl11b = FlowControl11bHead + ComputeTail;
  static constexpr auto FlowControl8Exp = FlowControl8a | FlowControl8b;
  static constexpr auto FlowControl9and11Exp =
      FlowControl9aHead | FlowControl9bHead | FlowControl11aHead |
      FlowControl11bHead;
  static constexpr auto FlowContorl8 = ikw<"if"> + Condition + FlowControl8Exp;
  static constexpr auto FlowControl9and11 =
      ikw<"if"> + Condition + FlowControl9and11Exp +
      option(lit<","> + option(ikw<"else">) + ref<ComputeBody>);
  static constexpr auto FlowControl10 =
      ikw<"if"> + Condition + ikw<"jump"> + FlowControl10Frag + lit<","> +
      ikw<"else"> + option(ref<ComputeBody> + lit<",">) + MovExp1_1;
  static constexpr auto LcntrV = ValueSkip | UReg;
  static constexpr auto FlowControl12 = ikw<"lcntr"> + lit<"="> + LcntrV +
                                        lit<","> + ikw<"do"> + JumpAddrIntOrPc +
                                        ikw<"until"> + ikw<"lce">;
  static constexpr auto FlowControl13 =
      ikw<"do"> + JumpAddrIntOrPc + ikw<"until"> + Condition;

  struct FlowControlBody
      : rule<as<instruction_text>(
            FlowContorl8 | FlowControl9and11 | FlowControl10 | FlowControl8a |
            FlowControl8b | FlowControl9a | FlowControl9b | FlowControl11a |
            FlowControl11b | FlowControl12 | FlowControl13)> {};

  struct FlowControl
      : rule<assign<&ast::FlowControl::raw>(ref<FlowControlBody>)> {};

  // ==================== immediate moves ====================
  static constexpr auto ImmMov14a = (MemDmInt | MemPmInt) + lit<"="> + UReg;
  static constexpr auto ImmMov14b = UReg + lit<"="> + (MemDmInt | MemPmInt);
  static constexpr auto ImmMov16 =
      (MemDmIaMb | MemPmIcMd) + lit<"="> + ValueSkip;
  static constexpr auto ImmMov17 = UReg2 + lit<"="> + ValueSkip;
  struct ImmMovBody : rule<as<instruction_text>(ImmMov14a | ImmMov14b |
                                                ImmMov16 | ImmMov17)> {};

  struct ImmMov : rule<assign<&ast::ImmMov::raw>(ref<ImmMovBody>)> {};

  // ==================== misc ====================
  static constexpr auto Misc20 =
      ikw<"push", "pop"> + ikw<"loop", "sts", "pcstk">;
  struct MiscBody
      : rule<as<instruction_text>(
            (ikw<"bit"> + ikw<"set", "clr", "tgl", "tst", "xor"> + SReg +
             ValueSkip) |
            (ikw<"bitrev"> + (MemIaInt | MemIcInt)) |
            (ikw<"modify"> + lit<"("> + IA + lit<","> + ValueSkip + lit<")">) |
            (ikw<"modify"> + lit<"("> + IC + lit<","> + ValueSkip + lit<")">) |
            (Misc20 + many(lit<","> + Misc20)) | (ikw<"flush"> + ikw<"cache">) |
            ikw<"nop", "idle", "idle16"> |
            (ikw<"cjump"> + JumpAddrIntOrPc + option(JumpModifier2)) |
            ikw<"rframe">)> {};

  struct Misc : rule<assign<&ast::Misc::raw>(ref<MiscBody>)> {};

  // ==================== declaration ====================
  static constexpr auto DeclF1 =
      some(append<&ast::Declaration::values>(ref<InitExpr>), lit<",">) |
      append<&ast::Declaration::values>(ref<StringLit>);
  static constexpr auto DeclF2 = (lit<"{"> + DeclF1 + lit<"}">) | DeclF1;

  static constexpr auto DeclExp1 =
      some(append<&ast::Declaration::names>(ref<ID>), lit<",">);
  static constexpr auto DeclExp2 =
      lit<"="> +
      some(append<&ast::Declaration::values>(ref<InitExpr>), lit<",">);
  static constexpr auto DeclExp3 = append<&ast::Declaration::names>(ref<ID>) +
                                   flag<&ast::Declaration::is_array>(lit<"[">) +
                                   lit<"]"> + option(lit<"="> + DeclF2);
  static constexpr auto DeclExp4 =
      append<&ast::Declaration::names>(ref<ID>) +
      flag<&ast::Declaration::is_array>(lit<"[">) +
      assign<&ast::Declaration::size>(ref<ValueExpr>) + lit<"]"> +
      option(lit<"="> + DeclF2);
  static constexpr auto DeclExp5 =
      append<&ast::Declaration::names>(ref<ID>) + lit<"="> +
      append<&ast::Declaration::values>(ref<ValueExpr>);

  struct Declaration : rule<ikw<".var"> + (DeclExp1 | DeclExp2 | DeclExp3 |
                                           DeclExp4 | DeclExp5)> {};

  // ==================== sections and segments ====================
  static constexpr auto SegQ1 =
      lit<"/"> + ikw<"pm", "code", "dm", "data64", "data">;
  static constexpr auto SegQ2 =
      lit<"/"> + ikw<"no_init", "zero_init", "runtime_init">;
  static constexpr auto SegQ3 = lit<"/"> + ikw<"dmaonly">;
  struct SegQualifier
      : rule<(SegQ1 + option(SegQ2 | SegQ3)) | (SegQ2 + option(SegQ1 | SegQ3)) |
             (SegQ3 + option(SegQ1 | SegQ2))> {};

  struct Sec
      : rule<ikw<".section"> +
             option(assign<&ast::SectionDecl::qualifier>(ref<SegQualifier>)) +
             assign<&ast::SectionDecl::name>(ref<ID>)> {};

  struct Seg : rule<ikw<".segment"> +
                    assign<&ast::SegmentDecl::qualifier>(ref<SegQualifier>) +
                    assign<&ast::SegmentDecl::name>(ref<ID>)> {};

  struct EndSeg : rule<create<ast::EndSeg> + ikw<".endseg">> {};

  // ==================== directives ====================
  // Directives with the same argument shape share one branch. Their
  // original keyword spelling remains in the tree.
  static constexpr auto no_argument_directive =
      ikw<".compress", ".forcecompress", ".list", ".nolist", ".list_data",
          ".list_datfile", ".list_wrapdata", ".newpage", ".nocompress",
          ".nolist_data", ".nolist_datfile", ".nolist_wrapdata", ".round_minus",
          ".round_nearest", ".round_plus", ".round_zero", ".previous">;
  static constexpr auto value_directive =
      ikw<".align", ".leftmargin", ".list_deftab", ".list_loctab",
          ".pagelength", ".pagewidth">;

  struct FileAttribute
      : rule<assign<&ast::FileAttribute::name>(ref<ID>) +
             option(lit<"="> + assign<&ast::FileAttribute::value>(
                                   ref<ID> | ref<STRING>))> {};

  struct DirectiveExp
      : rule<assign<&ast::Directive::keyword>(no_argument_directive) |
             (assign<&ast::Directive::keyword>(value_directive) +
              append<&ast::Directive::values>(ref<ValueExpr>)) |
             (assign<&ast::Directive::keyword>(ikw<".extern", ".global">) +
              some(append<&ast::Directive::names>(ref<ID>), lit<",">)) |
             (assign<&ast::Directive::keyword>(ikw<".file">) +
              append<&ast::Directive::strings>(ref<STRING>)) |
             (assign<&ast::Directive::keyword>(ikw<".import">) +
              some(append<&ast::Directive::strings>(ref<STRING>), lit<",">)) |
             (assign<&ast::Directive::keyword>(ikw<".file_attr">) +
              some(append<&ast::Directive::attributes>(ref<FileAttribute>),
                   lit<",">)) |
             (assign<&ast::Directive::keyword>(ikw<".precision">) +
              option(lit<"=">) +
              append<&ast::Directive::values>(ref<NumberLit>)) |
             (assign<&ast::Directive::keyword>(ikw<".weak">) +
              append<&ast::Directive::names>(ref<ID>))> {};

  // ==================== statement ====================
  struct Stmt
      : rule<ref<Compute> | ref<FlowControl> | ref<ImmMov> | ref<Misc> |
             ref<Declaration> | ref<IfComputeMov> | ref<ComputeMovExpr>> {};

  struct StmtAtom : rule<ref<Stmt> | ref<Sec> | ref<Seg> | ref<EndSeg> |
                         ref<DirectiveExp>> {};

  static constexpr auto label =
      append<&ast::Statement::labels>(ref<ID>) + lit<":">;
  static constexpr auto unlabelled =
      assign<&ast::Statement::atom>(ref<StmtAtom>) + lit<";">;
  // Only the last labels of a program may stand before no statement.
  struct Statement
      : rule<unlabelled | (some(label) + (unlabelled | &eof))> {};

  struct Program
      : rule<some(append<&ast::Program::statements>(ref<Statement>))> {};

  using entry = Program;
  using ignored = WS;
  using hidden = list<SL_COMMENT, ML_COMMENT>;
};

}  // namespace sharc
