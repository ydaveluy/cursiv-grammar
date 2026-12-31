// The llvmir language: its grammar.
#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "llvmir/ast.hpp"

namespace llvmir {

struct LlvmIr : cursiv::GrammarSpec {
  // ---- Trivia ----
  struct WS : terminal<some(cr<R"(\x00 \t\n\r)">)> {};
  struct COMMENT : terminal<lit<";"> + many(cr<R"(^\r\n)">)> {};

  struct BLOCK_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};

  // ---- Lexer fragments and terminals ----
  static constexpr auto AsciiLetter = cr<"A-Za-z">;
  static constexpr auto LetterCls = cr<"A-Za-z$._-">;
  static constexpr auto EscapeLetterCls = LetterCls | cr<R"(\\)">;
  static constexpr auto HexDigitCls = cr<"A-Fa-f0-9">;
  static constexpr auto SignCls = cr<"+-">;
  static constexpr auto NameBody = LetterCls + many(LetterCls | d);
  static constexpr auto EscapeNameBody =
      EscapeLetterCls + many(EscapeLetterCls | d);
  static constexpr auto IdBody = some(d);
  static constexpr auto QuotedStringBody =
      lit<"\""> + many(cr<R"(^")">) + lit<"\"">;
  static constexpr auto DwarfWordTail = many(AsciiLetter | d | lit<"_">);

  struct INT_LIT : terminal<(option(lit<"-">) + some(d)) |
                            (cr<"us"> + lit<"0x"> + some(HexDigitCls))> {};
  struct FLOAT_LIT
      : terminal<(option(SignCls) + some(d) + lit<"."> + many(d) +
                  option(cr<"eE"> + option(SignCls) + some(d))) |
                 (option(SignCls) + lit<"0x"> + some(HexDigitCls) + lit<"."> +
                  many(HexDigitCls) + cr<"pP"> + option(SignCls) + some(d)) |
                 (lit<"0x"> + option(cr<"KLMHR">) + some(HexDigitCls)) |
                 (lit<"f0x"> + some(HexDigitCls)) |
                 (SignCls + (lit<"inf"> | lit<"qnan"> |
                             ((lit<"nan"> | lit<"snan">)+lit<"(0x"> +
                              some(HexDigitCls) + lit<")">)))> {};
  struct WORD
      : terminal<(AsciiLetter | lit<"_">)+many(AsciiLetter | d | lit<"_">)> {};
  struct STRING_LIT : terminal<QuotedStringBody> {};
  struct GLOBAL_IDENT
      : terminal<lit<"@"> + (NameBody | QuotedStringBody | IdBody)> {};
  struct LOCAL_IDENT
      : terminal<lit<"%"> + (NameBody | QuotedStringBody | IdBody)> {};
  struct LABEL_IDENT : terminal<(some(LetterCls | d) + lit<":">) |
                                (QuotedStringBody + lit<":">)> {};
  struct SUMMARY_ID : terminal<lit<"^"> + IdBody> {};
  struct FIELD_NAME : terminal<as<[](std::string_view t) {
    return t.substr(0, t.size() - 1);
  }>((NameBody | QuotedStringBody) + lit<":">)> {};
  struct ATTR_GROUP_ID : terminal<lit<"#"> + IdBody> {};
  struct COMDAT_NAME : terminal<lit<"$"> + (NameBody | QuotedStringBody)> {};
  struct METADATA_NAME : terminal<lit<"!"> + EscapeNameBody> {};
  struct METADATA_ID : terminal<lit<"!"> + IdBody> {};
  struct INT_TYPE : terminal<lit<"i"> + some(d)> {};
  struct BYTE_TYPE : terminal<lit<"b"> + some(d)> {};
  struct DEBUG_RECORD : terminal<lit<"#dbg_"> + NameBody> {};
  struct DWARF_TAG : terminal<lit<"DW_TAG_"> + DwarfWordTail> {};
  struct DWARF_ATT_ENCODING : terminal<lit<"DW_ATE_"> + DwarfWordTail> {};
  struct DI_FLAG : terminal<lit<"DIFlag"> + DwarfWordTail> {};
  struct DISP_FLAG : terminal<lit<"DISPFlag"> + DwarfWordTail> {};
  struct DWARF_LANG : terminal<lit<"DW_LANG_"> + DwarfWordTail> {};
  struct DWARF_CC : terminal<lit<"DW_CC_"> + DwarfWordTail> {};
  struct CHECKSUM_KIND : terminal<lit<"CSK_"> + DwarfWordTail> {};
  struct DWARF_VIRTUALITY : terminal<lit<"DW_VIRTUALITY_"> + DwarfWordTail> {};
  struct DWARF_MACINFO : terminal<lit<"DW_MACINFO_"> + DwarfWordTail> {};
  struct DWARF_OP : terminal<lit<"DW_OP_"> + DwarfWordTail> {};

  // ---- Forward declarations: every rule referenced before its own
  // definition. `ref<R>` only needs R named, never complete. ----
  struct Type;
  struct Params;
  struct TypedValue;
  struct Constant;
  struct Value;
  struct MdString;
  struct MdRef;
  struct MdTuple;
  struct DiArgList;
  struct MdList;
  struct DiFlags;
  struct SpFlags;
  struct SpecializedMdNode;

  // ================= Attributes =================
  // Every param/return/func attribute and every section/partition/comdat/
  // align/gc/prefix/prologue/personality/sanitizer decoration is one of a
  // handful of shapes -- see ast::Attr.
  static constexpr auto BareAttrWord = kw<
      "allocalign", "allocptr", "alwaysinline", "argmemonly", "builtin", "cold",
      "convergent", "coro_elide_safe", "coro_only_destroy_when_complete",
      "dead_on_unwind", "disable_sanitizer_instrumentation", "flatten",
      "fn_ret_thunk_extern", "hot", "hybrid_patchable", "immarg",
      "inaccessiblemem_or_argmemonly", "inaccessiblememonly", "inlinehint",
      "inreg", "jumptable", "minsize", "mustprogress", "naked", "nest",
      "no_sanitize_address", "no_sanitize_hwaddress", "noalias", "nobuiltin",
      "nocallback", "nocapture", "nocf_check", "nocreateundeforpoison",
      "nodivergencesource", "noduplicate", "noext", "nofree", "noimplicitfloat",
      "noinline", "noipa", "nomerge", "nonlazybind", "nonnull", "nooutline",
      "noprofile", "norecurse", "noredzone", "noreturn", "nosanitize_bounds",
      "nosanitize_coverage", "nosync", "noundef", "nounwind",
      "null_pointer_is_valid", "optdebug", "optforfuzzing", "optnone",
      "optsize", "presplitcoroutine", "readnone", "readonly", "returned",
      "returns_twice", "safestack", "sanitize_address",
      "sanitize_address_dyninit", "sanitize_alloc_token", "sanitize_hwaddress",
      "sanitize_memory", "sanitize_memtag", "sanitize_numerical_stability",
      "sanitize_realtime", "sanitize_realtime_blocking", "sanitize_thread",
      "sanitize_type", "shadowcallstack", "signext", "skipprofile",
      "speculatable", "speculative_load_hardening", "ssp", "sspreq",
      "sspstrong", "strictfp", "swiftasync", "swifterror", "swiftself",
      "willreturn", "writable", "writeonly", "zeroext">;

  struct BareAttr : rule<assign<&ast::Attr::name>(BareAttrWord)> {};
  struct StringAttr : rule<assign<&ast::Attr::name>(ref<STRING_LIT>)> {};
  struct PairAttr : rule<assign<&ast::Attr::name>(ref<STRING_LIT>) + lit<"="> +
                         assign<&ast::Attr::stringArg>(ref<STRING_LIT>)> {};
  struct AttrGroupRefAttr : rule<assign<&ast::Attr::name>(ref<ATTR_GROUP_ID>)> {
  };

  struct AlignAttr
      : rule<assign<&ast::Attr::name>(kw<"align">) +
             (assign<&ast::Attr::intArg>(ref<INT_LIT>)  //
              | (lit<"("> + assign<&ast::Attr::intArg>(ref<INT_LIT>) +
                 lit<")">))> {};
  struct AlignPairAttr : rule<assign<&ast::Attr::name>(kw<"align">) + lit<"="> +
                              assign<&ast::Attr::intArg>(ref<INT_LIT>)> {};
  struct AlignStackAttr
      : rule<assign<&ast::Attr::name>(kw<"alignstack">) + lit<"("> +
             assign<&ast::Attr::intArg>(ref<INT_LIT>) + lit<")">> {};
  struct AlignStackPairAttr
      : rule<assign<&ast::Attr::name>(kw<"alignstack">) + lit<"="> +
             assign<&ast::Attr::intArg>(ref<INT_LIT>)> {};
  struct AllocKindAttr
      : rule<assign<&ast::Attr::name>(kw<"allockind">) + lit<"("> +
             assign<&ast::Attr::stringArg>(ref<STRING_LIT>) + lit<")">> {};
  struct AllocSizeAttr
      : rule<assign<&ast::Attr::name>(kw<"allocsize">) + lit<"("> +
             assign<&ast::Attr::intArg>(ref<INT_LIT>) +
             option(lit<","> + assign<&ast::Attr::intArg2>(ref<INT_LIT>)) +
             lit<")">> {};
  struct UnwindTableAttr
      : rule<assign<&ast::Attr::name>(kw<"uwtable">) +
             option(lit<"("> +
                    assign<&ast::Attr::stringArg>(kw<"async", "sync">) +
                    lit<")">)> {};
  struct VectorScaleRangeAttr
      : rule<assign<&ast::Attr::name>(kw<"vscale_range">) +
             option(
                 lit<"("> + assign<&ast::Attr::intArg>(ref<INT_LIT>) +
                 option(lit<","> + assign<&ast::Attr::intArg2>(ref<INT_LIT>)) +
                 lit<")">)> {};
  struct ByRefAttr : rule<assign<&ast::Attr::name>(kw<"byref">) + lit<"("> +
                          assign<&ast::Attr::typeArg>(ref<Type>) + lit<")">> {};
  struct ByvalAttr
      : rule<assign<&ast::Attr::name>(kw<"byval">) +
             option(lit<"("> + assign<&ast::Attr::typeArg>(ref<Type>) +
                    lit<")">)> {};
  struct DereferenceableAttr
      : rule<assign<&ast::Attr::name>(
                 kw<"dereferenceable", "dereferenceable_or_null">) +
             lit<"("> + assign<&ast::Attr::intArg>(ref<INT_LIT>) + lit<")">> {};
  struct ElementTypeAttr
      : rule<assign<&ast::Attr::name>(kw<"elementtype">) + lit<"("> +
             assign<&ast::Attr::typeArg>(ref<Type>) + lit<")">> {};
  struct InAllocaAttr
      : rule<assign<&ast::Attr::name>(kw<"inalloca">) + lit<"("> +
             assign<&ast::Attr::typeArg>(ref<Type>) + lit<")">> {};
  struct PreallocatedAttr
      : rule<assign<&ast::Attr::name>(kw<"preallocated">) + lit<"("> +
             assign<&ast::Attr::typeArg>(ref<Type>) + lit<")">> {};
  struct StructRetAttr
      : rule<assign<&ast::Attr::name>(kw<"sret">) + lit<"("> +
             assign<&ast::Attr::typeArg>(ref<Type>) + lit<")">> {};
  struct SectionAttr : rule<assign<&ast::Attr::name>(kw<"section">) +
                            assign<&ast::Attr::stringArg>(ref<STRING_LIT>)> {};
  struct PartitionAttr : rule<assign<&ast::Attr::name>(kw<"partition">) +
                              assign<&ast::Attr::stringArg>(ref<STRING_LIT>)> {
  };
  struct ComdatAttr
      : rule<assign<&ast::Attr::name>(kw<"comdat">) +
             option(lit<"("> + assign<&ast::Attr::stringArg>(ref<COMDAT_NAME>) +
                    lit<")">)> {};
  struct GcAttr : rule<assign<&ast::Attr::name>(kw<"gc">) +
                       assign<&ast::Attr::stringArg>(ref<STRING_LIT>)> {};
  struct PrefixAttr : rule<assign<&ast::Attr::name>(kw<"prefix">) +
                           assign<&ast::Attr::valueArg>(ref<TypedValue>)> {};
  struct PrologueAttr : rule<assign<&ast::Attr::name>(kw<"prologue">) +
                             assign<&ast::Attr::valueArg>(ref<TypedValue>)> {};
  struct PersonalityAttr : rule<assign<&ast::Attr::name>(kw<"personality">) +
                                assign<&ast::Attr::valueArg>(ref<TypedValue>)> {
  };
  // sanitizerKind's remaining word (globalField only, to keep BareAttrWord
  // free of a duplicate already-listed spelling)
  struct SanitizeMemtagAttr
      : rule<assign<&ast::Attr::name>(kw<"sanitize_memtag">)> {};

  struct AttrEntry
      : rule<(flag<&ast::AttrEntry::grouped>(lit<"(">) +
              many(append<&ast::AttrEntry::entries>(ref<AttrEntry>), lit<",">) +
              lit<")">) |
             (option(assign<&ast::AttrEntry::name>(ref<WORD>) + lit<":">) +
              some(append<&ast::AttrEntry::values>(ref<WORD> | ref<INT_LIT> |
                                                   lit<"|">)))> {};
  struct CompoundAttr
      : rule<assign<&ast::Attr::name>(kw<"memory", "captures", "nofpclass",
                                         "initializes", "denormal_fpenv">) +
             lit<"("> +
             many(append<&ast::Attr::entries>(ref<AttrEntry>), lit<",">) +
             lit<")">> {};
  struct RangeAttr
      : rule<assign<&ast::Attr::name>(kw<"range">) + lit<"("> +
             assign<&ast::Attr::typeArg>(ref<Type>) +
             assign<&ast::Attr::intArg>(ref<INT_LIT>) + lit<","> +
             assign<&ast::Attr::intArg2>(ref<INT_LIT>) + lit<")">> {};
  struct DeadOnReturnAttr
      : rule<assign<&ast::Attr::name>(kw<"dead_on_return">) +
             option(lit<"("> + assign<&ast::Attr::intArg>(ref<INT_LIT>) +
                    lit<")">)> {};
  struct CodeModelAttr : rule<assign<&ast::Attr::name>(kw<"code_model">) +
                              assign<&ast::Attr::stringArg>(ref<STRING_LIT>)> {
  };
  static constexpr auto Attribute =
      ref<StringAttr> | ref<PairAttr> | ref<AlignAttr> | ref<AlignStackAttr> |
      ref<ByRefAttr> | ref<ByvalAttr> | ref<DereferenceableAttr> |
      ref<ElementTypeAttr> | ref<InAllocaAttr> | ref<BareAttr> |
      ref<PreallocatedAttr> | ref<StructRetAttr> | ref<AttrGroupRefAttr> |
      ref<AlignPairAttr> | ref<AlignStackPairAttr> | ref<AllocKindAttr> |
      ref<AllocSizeAttr> | ref<UnwindTableAttr> | ref<VectorScaleRangeAttr> |
      ref<CompoundAttr> | ref<RangeAttr> | ref<DeadOnReturnAttr>;
  static constexpr auto ParamAttribute = Attribute;
  static constexpr auto ReturnAttribute = Attribute;
  static constexpr auto FuncAttribute = Attribute;
  static constexpr auto GroupAttribute =
      ref<AlignPairAttr> | ref<AlignStackPairAttr> |
      (!(kw<"align", "alignstack"> | ref<ATTR_GROUP_ID>)+FuncAttribute);
  static constexpr auto GlobalField =
      ref<SectionAttr> | ref<PartitionAttr> | ref<ComdatAttr> | ref<AlignAttr> |
      ref<BareAttr> | ref<SanitizeMemtagAttr> | ref<CodeModelAttr>;
  static constexpr auto FuncHdrField =
      FuncAttribute | ref<SectionAttr> | ref<PartitionAttr> | ref<ComdatAttr> |
      ref<AlignAttr> | ref<GcAttr> | ref<PrefixAttr> | ref<PrologueAttr> |
      ref<PersonalityAttr>;

  // ================= Types =================
  static constexpr auto FloatKindWord =
      kw<"half", "bfloat", "float", "double", "x86_fp80", "fp128", "ppc_fp128">;

  struct ByteType : rule<assign<&ast::ByteType::text>(ref<BYTE_TYPE>)> {};
  struct TargetType : rule<kw<"target"> + lit<"("> +
                           assign<&ast::TargetType::name>(ref<STRING_LIT>) +
                           many(lit<","> + append<&ast::TargetType::parameters>(
                                               ref<Type> | ref<INT_LIT>)) +
                           lit<")">> {};
  struct IntType : rule<assign<&ast::IntType::text>(ref<INT_TYPE>)> {};
  struct OpaquePointerType
      : rule<kw<"ptr"> +
             option(kw<"addrspace"> + lit<"("> +
                    assign<&ast::PointerType::addrSpace>(ref<INT_LIT>) +
                    lit<")">)> {};
  struct VectorType
      : rule<(lit<"<"> + assign<&ast::VectorType::length>(ref<INT_LIT>) +
              kw<"x"> + assign<&ast::VectorType::element>(ref<Type>) +
              lit<">">)  //
             | (lit<"<"> + flag<&ast::VectorType::scalable>(kw<"vscale">) +
                kw<"x"> + assign<&ast::VectorType::length>(ref<INT_LIT>) +
                kw<"x"> + assign<&ast::VectorType::element>(ref<Type>) +
                lit<">">)> {};
  struct ArrayType
      : rule<lit<"["> + assign<&ast::ArrayType::length>(ref<INT_LIT>) +
             kw<"x"> + assign<&ast::ArrayType::element>(ref<Type>) + lit<"]">> {
  };
  struct StructType
      : rule<(lit<"{"> +
              many(append<&ast::StructType::members>(ref<Type>), lit<",">) +
              lit<"}">)  //
             | (flag<&ast::StructType::packed>(lit<"<">) + lit<"{"> +
                many(append<&ast::StructType::members>(ref<Type>), lit<",">) +
                lit<"}"> + lit<">">)> {};

  struct TypeBase : rule<create<ast::VoidType>(kw<"void">)                  //
                         | create<ast::OpaqueType>(kw<"opaque">)            //
                         | ref<ByteType> | ref<TargetType> | ref<IntType>   //
                         | assign<&ast::FloatType::keyword>(FloatKindWord)  //
                         | ref<OpaquePointerType>                           //
                         | ref<VectorType>                                  //
                         | create<ast::LabelType>(kw<"label">)              //
                         | ref<ArrayType>                                   //
                         | ref<StructType>                                  //
                         | assign<&ast::NamedType::name>(ref<LOCAL_IDENT>)  //
                         | create<ast::AmxType>(kw<"x86_amx">) |
                         create<ast::MmxType>(kw<"x86_mmx">)    //
                         | create<ast::TokenType>(kw<"token">)  //
                         | create<ast::MetadataType>(kw<"metadata">)> {};

  struct Type
      : rule<ref<TypeBase> +
             many(
                 nest<&ast::PointerType::pointee>(
                     option(kw<"addrspace"> + lit<"("> +
                            assign<&ast::PointerType::addrSpace>(ref<INT_LIT>) +
                            lit<")">) +
                     lit<"*">)  //
                 | nest<&ast::FunctionType::returnType>(
                       lit<"("> +
                       assign<&ast::FunctionType::params>(ref<Params>) +
                       lit<")">))> {};

  struct Param : rule<assign<&ast::Param::type>(ref<Type>) +
                      many(append<&ast::Param::attrs>(ParamAttribute)) +
                      option(assign<&ast::Param::name>(ref<LOCAL_IDENT>))> {};
  struct Params
      : rule<flag<&ast::Params::variadic>(lit<"...">)  //
             | (some(append<&ast::Params::params>(ref<Param>), lit<",">) +
                option(lit<","> + flag<&ast::Params::variadic>(lit<"...">)))  //
             | create<ast::Params>> {};

  // ================= Values and constants =================
  struct TypedValue : rule<assign<&ast::TypedValue::type>(ref<Type>) +
                           assign<&ast::TypedValue::value>(ref<Value>)> {};
  struct GepIndex
      : rule<option(flag<&ast::TypedValue::inRange>(kw<"inrange">)) +
             assign<&ast::TypedValue::type>(ref<Type>) +
             assign<&ast::TypedValue::value>(ref<Constant>)> {};
  struct BareValue : rule<assign<&ast::TypedValue::value>(ref<Value>)> {};

  struct InlineAsm
      : rule<kw<"asm"> +
             option(flag<&ast::InlineAsm::sideEffect>(kw<"sideeffect">)) +
             option(flag<&ast::InlineAsm::alignStack>(kw<"alignstack">)) +
             option(flag<&ast::InlineAsm::intelDialect>(kw<"inteldialect">)) +
             option(flag<&ast::InlineAsm::unwind>(kw<"unwind">)) +
             assign<&ast::InlineAsm::code>(ref<STRING_LIT>) + lit<","> +
             assign<&ast::InlineAsm::constraints>(ref<STRING_LIT>)> {};

  static constexpr auto GepFlagWord = kw<"inbounds", "nuw", "nusw">;
  static constexpr auto OverflowFlagWord = kw<"nsw", "nuw">;
  static constexpr auto IPredWord =
      kw<"eq", "ne", "sge", "sgt", "sle", "slt", "uge", "ugt", "ule", "ult">;
  static constexpr auto FPredWord =
      kw<"false", "oeq", "oge", "ogt", "ole", "olt", "one", "ord", "true",
         "ueq", "uge", "ugt", "ule", "ult", "une", "uno">;

  template <cursiv::str Kw>
  struct ConstBin2
      : rule<assign<&ast::ConstantExpr::op>(kw<Kw>) + lit<"("> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<","> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<")">> {
  };
  template <cursiv::str Kw>
  struct ConstBin2Ovf
      : rule<assign<&ast::ConstantExpr::op>(kw<Kw>) +
             many(append<&ast::ConstantExpr::flags>(OverflowFlagWord)) +
             lit<"("> + append<&ast::ConstantExpr::operands>(ref<TypedValue>) +
             lit<","> + append<&ast::ConstantExpr::operands>(ref<TypedValue>) +
             lit<")">> {};
  template <cursiv::str Kw>
  struct ConstBin2Exact
      : rule<assign<&ast::ConstantExpr::op>(kw<Kw>) +
             option(append<&ast::ConstantExpr::flags>(kw<"exact">)) + lit<"("> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<","> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<")">> {
  };
  template <cursiv::str Kw>
  struct ConstBin3
      : rule<assign<&ast::ConstantExpr::op>(kw<Kw>) + lit<"("> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<","> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<","> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<")">> {
  };
  template <cursiv::str Kw>
  struct ConstConv
      : rule<assign<&ast::ConstantExpr::op>(kw<Kw>) + lit<"("> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + kw<"to"> +
             assign<&ast::ConstantExpr::destType>(ref<Type>) + lit<")">> {};

  struct ConstFNeg
      : rule<assign<&ast::ConstantExpr::op>(kw<"fneg">) + lit<"("> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<")">> {
  };
  struct ConstGetElementPtr
      : rule<assign<&ast::ConstantExpr::op>(kw<"getelementptr">) +
             many(append<&ast::ConstantExpr::flags>(GepFlagWord)) +
             option(kw<"inrange"> + lit<"("> +
                    assign<&ast::ConstantExpr::inRangeStart>(ref<INT_LIT>) +
                    lit<","> +
                    assign<&ast::ConstantExpr::inRangeEnd>(ref<INT_LIT>) +
                    lit<")">) +
             lit<"("> + assign<&ast::ConstantExpr::gepType>(ref<Type>) +
             lit<","> + append<&ast::ConstantExpr::operands>(ref<TypedValue>) +
             many(lit<","> +
                  append<&ast::ConstantExpr::operands>(ref<GepIndex>)) +
             lit<")">> {};
  struct ConstICmp
      : rule<assign<&ast::ConstantExpr::op>(kw<"icmp">) +
             assign<&ast::ConstantExpr::predicate>(IPredWord) + lit<"("> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<","> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<")">> {
  };
  struct ConstFCmp
      : rule<assign<&ast::ConstantExpr::op>(kw<"fcmp">) +
             assign<&ast::ConstantExpr::predicate>(FPredWord) + lit<"("> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<","> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<")">> {
  };

  struct ConstSplat
      : rule<assign<&ast::ConstantExpr::op>(kw<"splat">) + lit<"("> +
             append<&ast::ConstantExpr::operands>(ref<TypedValue>) + lit<")">> {
  };
  struct ConstPtrAuth
      : rule<assign<&ast::ConstantExpr::op>(kw<"ptrauth">) + lit<"("> +
             many(append<&ast::ConstantExpr::operands>(ref<TypedValue>),
                  lit<",">) +
             lit<")">> {};
  static constexpr auto ConstantExprAlt =
      ref<ConstSplat> | ref<ConstPtrAuth> | ref<ConstFNeg> |
      ref<ConstBin2Ovf<"add">> | ref<ConstBin2Ovf<"sub">> |
      ref<ConstBin2Ovf<"mul">> | ref<ConstBin2Ovf<"shl">> |
      ref<ConstBin2Exact<"lshr">> | ref<ConstBin2Exact<"ashr">> |
      ref<ConstBin2<"and">> | ref<ConstBin2<"or">> | ref<ConstBin2<"xor">> |
      ref<ConstBin2<"extractelement">> | ref<ConstBin3<"insertelement">> |
      ref<ConstBin3<"shufflevector">> | ref<ConstGetElementPtr> |
      ref<ConstConv<"trunc">> | ref<ConstConv<"zext">> |
      ref<ConstConv<"sext">> | ref<ConstConv<"fptrunc">> |
      ref<ConstConv<"fpext">> | ref<ConstConv<"fptoui">> |
      ref<ConstConv<"fptosi">> | ref<ConstConv<"uitofp">> |
      ref<ConstConv<"sitofp">> | ref<ConstConv<"ptrtoaddr">> |
      ref<ConstConv<"ptrtoint">> | ref<ConstConv<"inttoptr">> |
      ref<ConstConv<"bitcast">> | ref<ConstConv<"addrspacecast">> |
      ref<ConstICmp> | ref<ConstFCmp> | ref<ConstBin3<"select">>;

  struct StructConst
      : rule<(lit<"{"> +
              many(append<&ast::StructConst::members>(ref<TypedValue>),
                   lit<",">) +
              lit<"}">)  //
             | (flag<&ast::StructConst::packed>(lit<"<">) + lit<"{"> +
                many(append<&ast::StructConst::members>(ref<TypedValue>),
                     lit<",">) +
                lit<"}"> + lit<">">)> {};
  struct ArrayConst
      : rule<(kw<"c"> + assign<&ast::ArrayConst::cString>(ref<STRING_LIT>))  //
             | (lit<"["> +
                many(append<&ast::ArrayConst::elements>(ref<TypedValue>),
                     lit<",">) +
                lit<"]">)> {};
  struct VectorConst
      : rule<lit<"<"> +
             many(append<&ast::VectorConst::elements>(ref<TypedValue>),
                  lit<",">) +
             lit<">">> {};

  struct Constant
      : rule<assign<&ast::BoolConst::value>(kw<"true", "false">)           //
             | assign<&ast::IntConst::text>(ref<INT_LIT>)                  //
             | assign<&ast::FloatConst::text>(ref<FLOAT_LIT>)              //
             | assign<&ast::KeywordConst::keyword>(kw<"null">)             //
             | assign<&ast::KeywordConst::keyword>(kw<"none">)             //
             | ref<StructConst>                                            //
             | ref<ArrayConst>                                             //
             | ref<VectorConst>                                            //
             | assign<&ast::KeywordConst::keyword>(kw<"zeroinitializer">)  //
             | assign<&ast::Ident::name>(ref<GLOBAL_IDENT>)                //
             | assign<&ast::KeywordConst::keyword>(kw<"undef">)            //
             | assign<&ast::KeywordConst::keyword>(kw<"poison">)           //
             | (kw<"blockaddress"> + lit<"("> +
                assign<&ast::BlockAddressConst::function>(ref<GLOBAL_IDENT>) +
                lit<","> +
                assign<&ast::BlockAddressConst::block>(ref<LOCAL_IDENT>) +
                lit<")">)  //
             | (kw<"dso_local_equivalent"> +
                assign<&ast::DsoLocalEquivalentConst::target>(
                    ref<GLOBAL_IDENT>))  //
             | (kw<"no_cfi"> +
                assign<&ast::NoCfiConst::target>(ref<GLOBAL_IDENT>))  //
             | ConstantExprAlt> {};

  struct Value : rule<ref<Constant>                                  //
                      | assign<&ast::Ident::name>(ref<LOCAL_IDENT>)  //
                      | ref<InlineAsm>> {};

  struct CallingConv
      : rule<
            (assign<&ast::CallingConv::keyword>(kw<"riscv_vls_cc">) +
             option(lit<"("> + assign<&ast::CallingConv::intArg>(ref<INT_LIT>) +
                    lit<")">)) |
            assign<&ast::CallingConv::keyword>(
                kw<"aarch64_sme_preservemost_from_x0",
                   "aarch64_sme_preservemost_from_x1",
                   "aarch64_sme_preservemost_from_x2", "aarch64_sve_vector_pcs",
                   "aarch64_vector_pcs", "amdgpu_cs", "amdgpu_cs_chain",
                   "amdgpu_cs_chain_preserve", "amdgpu_es", "amdgpu_gfx",
                   "amdgpu_gfx_whole_wave", "amdgpu_gs", "amdgpu_hs",
                   "amdgpu_kernel", "amdgpu_ls", "amdgpu_ps", "amdgpu_vs",
                   "anyregcc", "arm_aapcs_vfpcc", "arm_aapcscc", "arm_apcscc",
                   "avr_intrcc", "avr_signalcc", "ccc", "cfguard_checkcc",
                   "cheriot_compartmentcallcc", "cheriot_compartmentcalleecc",
                   "cheriot_librarycallcc", "coldcc", "cxx_fast_tlscc",
                   "fastcc", "ghccc", "graalcc", "hhvm_ccc", "hhvmcc",
                   "intel_ocl_bicc", "m68k_rtdcc", "msp430_intrcc",
                   "preserve_allcc", "preserve_mostcc", "preserve_nonecc",
                   "ptx_device", "ptx_kernel", "riscv_vector_cc", "spir_func",
                   "spir_kernel", "swiftcc", "swifttailcc", "tailcc",
                   "webkit_jscc", "win64cc", "x86_64_sysvcc", "x86_fastcallcc",
                   "x86_intrcc", "x86_regcallcc", "x86_stdcallcc",
                   "x86_thiscallcc", "x86_vectorcallcc">) |
            (lit<"cc"> + assign<&ast::CallingConv::intArg>(ref<INT_LIT>))> {};

  // ================= Metadata =================
  // Every `!DIXxx(...)` node is a kind plus `name: value` fields; every field
  // value is one of a handful of shapes. See ast::NamedField / ast.hpp.
  static constexpr auto NamedFieldValue =
      ref<TypedValue> | ref<MdString> | ref<MdTuple> | ref<MdRef> |
      ref<DiArgList> | ref<SpecializedMdNode> | ref<STRING_LIT> | ref<INT_LIT> |
      ref<WORD> | ref<DiFlags> | ref<SpFlags> | ref<MdList>;

  struct MdRef : rule<assign<&ast::MdRef::id>(ref<METADATA_ID>)> {};
  struct MdString
      : rule<lit<"!"> + assign<&ast::MdString::text>(ref<STRING_LIT>)> {};
  struct DiArgList
      : rule<lit<"!DIArgList"> + lit<"("> +
             many(append<&ast::DiArgList::args>(ref<TypedValue>), lit<",">) +
             lit<")">> {};
  struct MdTuple
      : rule<lit<"!"> + lit<"{"> +
             many(append<&ast::MdTuple::elements>(NamedFieldValue), lit<",">) +
             lit<"}">> {};
  struct MdList
      : rule<lit<"{"> +
             many(append<&ast::MdList::items>(NamedFieldValue), lit<",">) +
             lit<"}">> {};
  struct DiFlags
      : rule<some(append<&ast::MdList::items>(ref<DI_FLAG>), lit<"|">)> {};
  struct SpFlags
      : rule<some(append<&ast::MdList::items>(ref<INT_LIT> | ref<DISP_FLAG>),
                  lit<"|">)> {};
  struct NamedField : rule<assign<&ast::NamedField::name>(ref<FIELD_NAME>) +
                           assign<&ast::NamedField::value>(NamedFieldValue)> {};

  struct SpecializedMdNode
      : rule<assign<&ast::SpecializedMdNode::kind>(ref<METADATA_NAME>) +
             lit<"("> +
             many(append<&ast::SpecializedMdNode::fields>(ref<NamedField>) |
                      append<&ast::SpecializedMdNode::positional>(ref<INT_LIT> |
                                                                  ref<WORD>),
                  lit<",">) +
             lit<")">> {};

  static constexpr auto MdNode =
      ref<MdTuple> | ref<MdRef> | ref<SpecializedMdNode>;
  struct MdAttachment
      : rule<assign<&ast::MdAttachment::name>(ref<METADATA_NAME>) +
             assign<&ast::MdAttachment::node>(MdNode)> {};

  template <auto Member>
  static constexpr auto MdAttachments =
      many(lit<","> + append<Member>(ref<MdAttachment>));

  // ================= Instructions and terminators =================
  struct Label
      : rule<kw<"label"> + assign<&ast::Label::name>(ref<LOCAL_IDENT>)> {};

  static constexpr auto FastMathFlagWord =
      kw<"afn", "arcp", "contract", "fast", "ninf", "nnan", "nsz", "reassoc">;
  static constexpr auto AtomicOrderingWord =
      kw<"acq_rel", "acquire", "monotonic", "release", "seq_cst", "unordered">;
  static constexpr auto AtomicOpWord =
      kw<"add", "and", "fadd", "fmax", "fmin", "fsub", "max", "min", "nand",
         "or", "sub", "umax", "umin", "xchg", "xor", "uinc_wrap", "udec_wrap",
         "usub_cond", "usub_sat", "fmaximum", "fminimum", "fmaximumnum",
         "fminimumnum">;

  template <auto Member>
  static constexpr auto SyncScopeOpt = option(
      kw<"syncscope"> + lit<"("> + assign<Member>(ref<STRING_LIT>) + lit<")">);
  template <auto Member>
  static constexpr auto Alignments =
      many(lit<","> + kw<"align"> + append<Member>(ref<INT_LIT>));
  template <auto Member>
  static constexpr auto AddressSpaces =
      many(lit<","> + kw<"addrspace"> + lit<"("> +
           append<Member>(ref<INT_LIT>) + lit<")">);

  struct CallArg
      : rule<(!kw<"metadata"> + assign<&ast::CallArg::type>(ref<Type>) +
              many(append<&ast::CallArg::attrs>(ParamAttribute)) +
              assign<&ast::CallArg::value>(ref<Value>))  //
             | (flag<&ast::CallArg::isMetadata>(kw<"metadata">) +
                assign<&ast::CallArg::metadata>(NamedFieldValue))> {};

  template <cursiv::str Kw>
  static constexpr auto InstBin2Ovf =
      assign<&ast::GenericInst::op>(kw<Kw>) +
      many(append<&ast::GenericInst::flags>(OverflowFlagWord)) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<BareValue>);
  template <cursiv::str Kw>
  static constexpr auto InstBin2Fmf =
      assign<&ast::GenericInst::op>(kw<Kw>) +
      many(append<&ast::GenericInst::flags>(FastMathFlagWord)) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<BareValue>);
  template <cursiv::str Kw>
  static constexpr auto InstBin2Exact =
      assign<&ast::GenericInst::op>(kw<Kw>) +
      option(append<&ast::GenericInst::flags>(kw<"exact">)) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<BareValue>);
  template <cursiv::str Kw>
  static constexpr auto InstBin2Plain =
      assign<&ast::GenericInst::op>(kw<Kw>) +
      option(append<&ast::GenericInst::flags>(kw<"disjoint">)) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<BareValue>);
  template <cursiv::str Kw>
  static constexpr auto InstBin2Typed =
      assign<&ast::GenericInst::op>(kw<Kw>) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<TypedValue>);
  template <cursiv::str Kw>
  static constexpr auto InstBin3Typed =
      assign<&ast::GenericInst::op>(kw<Kw>) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<TypedValue>);
  template <cursiv::str Kw>
  static constexpr auto InstConv =
      assign<&ast::GenericInst::op>(kw<Kw>) +
      many(append<&ast::GenericInst::flags>(FastMathFlagWord |
                                            OverflowFlagWord | kw<"nneg">)) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + kw<"to"> +
      assign<&ast::GenericInst::type>(ref<Type>);

  static constexpr auto InstFNeg =
      assign<&ast::GenericInst::op>(kw<"fneg">) +
      many(append<&ast::GenericInst::flags>(FastMathFlagWord)) +
      append<&ast::GenericInst::operands>(ref<TypedValue>);
  static constexpr auto InstExtractValue =
      assign<&ast::GenericInst::op>(kw<"extractvalue">) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) +
      some(lit<","> + append<&ast::GenericInst::indices>(ref<INT_LIT>));
  static constexpr auto InstInsertValue =
      assign<&ast::GenericInst::op>(kw<"insertvalue">) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<TypedValue>) +
      some(lit<","> + append<&ast::GenericInst::indices>(ref<INT_LIT>));
  static constexpr auto InstAlloca =
      assign<&ast::GenericInst::op>(kw<"alloca">) +
      option(append<&ast::GenericInst::flags>(kw<"inalloca">)) +
      option(append<&ast::GenericInst::flags>(kw<"swifterror">)) +
      assign<&ast::GenericInst::type>(ref<Type>) +
      option(lit<","> + append<&ast::GenericInst::operands>(ref<TypedValue>)) +
      Alignments<&ast::GenericInst::align> +
      AddressSpaces<&ast::GenericInst::addrSpace>;
  static constexpr auto InstLoad =
      (assign<&ast::GenericInst::op>(kw<"load">) +
       option(append<&ast::GenericInst::flags>(kw<"volatile">)) +
       assign<&ast::GenericInst::type>(ref<Type>) + lit<","> +
       append<&ast::GenericInst::operands>(ref<TypedValue>) +
       Alignments<&ast::GenericInst::align>)  //
      | (assign<&ast::GenericInst::op>(kw<"load">) +
         append<&ast::GenericInst::flags>(kw<"atomic">) +
         option(append<&ast::GenericInst::flags>(kw<"volatile">)) +
         assign<&ast::GenericInst::type>(ref<Type>) + lit<","> +
         append<&ast::GenericInst::operands>(ref<TypedValue>) +
         SyncScopeOpt<&ast::GenericInst::syncScope> +
         append<&ast::GenericInst::orderings>(AtomicOrderingWord) +
         Alignments<&ast::GenericInst::align>);
  static constexpr auto InstStore =
      (assign<&ast::GenericInst::op>(kw<"store">) +
       option(append<&ast::GenericInst::flags>(kw<"volatile">)) +
       append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
       append<&ast::GenericInst::operands>(ref<TypedValue>) +
       Alignments<&ast::GenericInst::align>)  //
      | (assign<&ast::GenericInst::op>(kw<"store">) +
         append<&ast::GenericInst::flags>(kw<"atomic">) +
         option(append<&ast::GenericInst::flags>(kw<"volatile">)) +
         append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
         append<&ast::GenericInst::operands>(ref<TypedValue>) +
         SyncScopeOpt<&ast::GenericInst::syncScope> +
         append<&ast::GenericInst::orderings>(AtomicOrderingWord) +
         Alignments<&ast::GenericInst::align>);
  static constexpr auto InstFence =
      assign<&ast::GenericInst::op>(kw<"fence">) +
      SyncScopeOpt<&ast::GenericInst::syncScope> +
      append<&ast::GenericInst::orderings>(AtomicOrderingWord);
  static constexpr auto InstCmpXchg =
      assign<&ast::GenericInst::op>(kw<"cmpxchg">) +
      option(append<&ast::GenericInst::flags>(kw<"weak">)) +
      option(append<&ast::GenericInst::flags>(kw<"volatile">)) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<TypedValue>) +
      SyncScopeOpt<&ast::GenericInst::syncScope> +
      append<&ast::GenericInst::orderings>(AtomicOrderingWord) +
      append<&ast::GenericInst::orderings>(AtomicOrderingWord) +
      Alignments<&ast::GenericInst::align>;
  static constexpr auto InstAtomicRmw =
      assign<&ast::GenericInst::op>(kw<"atomicrmw">) +
      option(append<&ast::GenericInst::flags>(kw<"volatile">)) +
      option(append<&ast::GenericInst::flags>(kw<"elementwise">)) +
      assign<&ast::GenericInst::predicate>(AtomicOpWord) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<TypedValue>) +
      SyncScopeOpt<&ast::GenericInst::syncScope> +
      append<&ast::GenericInst::orderings>(AtomicOrderingWord) +
      Alignments<&ast::GenericInst::align>;
  static constexpr auto InstGetElementPtr =
      assign<&ast::GenericInst::op>(kw<"getelementptr">) +
      many(append<&ast::GenericInst::flags>(GepFlagWord)) +
      assign<&ast::GenericInst::type>(ref<Type>) + lit<","> +
      some(append<&ast::GenericInst::operands>(ref<TypedValue>), lit<",">);
  static constexpr auto InstICmp =
      assign<&ast::GenericInst::op>(kw<"icmp">) +
      option(append<&ast::GenericInst::flags>(kw<"samesign">)) +
      assign<&ast::GenericInst::predicate>(IPredWord) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<BareValue>);
  static constexpr auto InstFCmp =
      assign<&ast::GenericInst::op>(kw<"fcmp">) +
      many(append<&ast::GenericInst::flags>(FastMathFlagWord)) +
      assign<&ast::GenericInst::predicate>(FPredWord) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<BareValue>);
  static constexpr auto InstSelect =
      assign<&ast::GenericInst::op>(kw<"select">) +
      many(append<&ast::GenericInst::flags>(FastMathFlagWord)) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      append<&ast::GenericInst::operands>(ref<TypedValue>);
  static constexpr auto InstFreeze =
      assign<&ast::GenericInst::op>(kw<"freeze">) +
      append<&ast::GenericInst::operands>(ref<TypedValue>);
  static constexpr auto InstVaArg =
      assign<&ast::GenericInst::op>(kw<"va_arg">) +
      append<&ast::GenericInst::operands>(ref<TypedValue>) + lit<","> +
      assign<&ast::GenericInst::type>(ref<Type>);
  static constexpr auto InstLandingPad =
      assign<&ast::GenericInst::op>(kw<"landingpad">) +
      assign<&ast::GenericInst::type>(ref<Type>) +
      option(append<&ast::GenericInst::flags>(kw<"cleanup">)) +
      many(append<&ast::GenericInst::clauseTypes>(kw<"catch", "filter">) +
           append<&ast::GenericInst::operands>(ref<TypedValue>));
  static constexpr auto InstCatchPad =
      assign<&ast::GenericInst::op>(kw<"catchpad">) + kw<"within"> +
      assign<&ast::GenericInst::withinToken>(ref<LOCAL_IDENT>) + lit<"["> +
      many(append<&ast::GenericInst::exceptionArgs>(ref<CallArg>), lit<",">) +
      lit<"]">;
  static constexpr auto InstCleanupPad =
      assign<&ast::GenericInst::op>(kw<"cleanuppad">) + kw<"within"> +
      assign<&ast::GenericInst::withinToken>(kw<"none"> | ref<LOCAL_IDENT>) +
      lit<"["> +
      many(append<&ast::GenericInst::exceptionArgs>(ref<CallArg>), lit<",">) +
      lit<"]">;

  static constexpr auto ValueInstructionAlt =
      InstFNeg | InstBin2Ovf<"add"> | InstBin2Fmf<"fadd"> | InstBin2Ovf<"sub"> |
      InstBin2Fmf<"fsub"> | InstBin2Ovf<"mul"> | InstBin2Fmf<"fmul"> |
      InstBin2Exact<"udiv"> | InstBin2Exact<"sdiv"> | InstBin2Fmf<"fdiv"> |
      InstBin2Plain<"urem"> | InstBin2Plain<"srem"> | InstBin2Fmf<"frem"> |
      InstBin2Ovf<"shl"> | InstBin2Exact<"lshr"> | InstBin2Exact<"ashr"> |
      InstBin2Plain<"and"> | InstBin2Plain<"or"> | InstBin2Plain<"xor"> |
      InstBin2Typed<"extractelement"> | InstBin3Typed<"insertelement"> |
      InstBin3Typed<"shufflevector"> | InstExtractValue | InstInsertValue |
      InstAlloca | InstLoad | InstCmpXchg | InstAtomicRmw | InstGetElementPtr |
      InstConv<"trunc"> | InstConv<"zext"> | InstConv<"sext"> |
      InstConv<"fptrunc"> | InstConv<"fpext"> | InstConv<"fptoui"> |
      InstConv<"fptosi"> | InstConv<"uitofp"> | InstConv<"sitofp"> |
      InstConv<"ptrtoaddr"> | InstConv<"ptrtoint"> | InstConv<"inttoptr"> |
      InstConv<"bitcast"> | InstConv<"addrspacecast"> | InstICmp | InstFCmp |
      InstSelect | InstFreeze | InstVaArg | InstLandingPad | InstCatchPad |
      InstCleanupPad;

  struct PhiIncoming
      : rule<lit<"["> + assign<&ast::PhiIncoming::value>(ref<Value>) +
             lit<","> + assign<&ast::PhiIncoming::block>(ref<LOCAL_IDENT>) +
             lit<"]">> {};
  static constexpr auto PhiInstBody =
      kw<"phi"> + many(append<&ast::PhiInst::fastMathFlags>(FastMathFlagWord)) +
      assign<&ast::PhiInst::type>(ref<Type>) +
      many(append<&ast::PhiInst::incomings>(ref<PhiIncoming>), lit<",">);

  struct OperandBundle
      : rule<assign<&ast::OperandBundle::tag>(ref<STRING_LIT>) + lit<"("> +
             many(append<&ast::OperandBundle::args>(ref<TypedValue>),
                  lit<",">) +
             lit<")">> {};

  template <auto Member>
  static constexpr auto ArgList = option(
      flag<&ast::CallInst::forwardsVarargs>(lit<"...">) |
      (some(append<Member>(ref<CallArg>), lit<",">) +
       option(lit<","> + flag<&ast::CallInst::forwardsVarargs>(lit<"...">))));
  template <auto Member>
  static constexpr auto Bundles = option(
      lit<"["> + some(append<Member>(ref<OperandBundle>), lit<",">) + lit<"]">);

  static constexpr auto CallInstBody =
      option(
          assign<&ast::CallInst::tailKind>(kw<"musttail", "notail", "tail">)) +
      assign<&ast::CallInst::kind>(kw<"call">) +
      many(append<&ast::CallInst::fastMathFlags>(FastMathFlagWord)) +
      option(assign<&ast::CallInst::callingConv>(ref<CallingConv>)) +
      many(append<&ast::CallInst::returnAttrs>(ReturnAttribute)) +
      option(kw<"addrspace"> + lit<"("> +
             assign<&ast::CallInst::addrSpace>(ref<INT_LIT>) + lit<")">) +
      assign<&ast::CallInst::type>(ref<Type>) +
      assign<&ast::CallInst::callee>(ref<Value>) + lit<"("> +
      ArgList<&ast::CallInst::args> + lit<")"> +
      many(append<&ast::CallInst::funcAttrs>(FuncAttribute)) +
      Bundles<&ast::CallInst::bundles>;

  // ---- Terminators ----
  static constexpr auto RetInstBody =
      kw<"ret"> + (kw<"void"> | assign<&ast::RetInst::value>(ref<TypedValue>));
  static constexpr auto BrInstBody =
      kw<"br"> + assign<&ast::BrInst::target>(ref<Label>);
  static constexpr auto CondBrInstBody =
      kw<"br"> + assign<&ast::CondBrInst::cond>(ref<TypedValue>) + lit<","> +
      assign<&ast::CondBrInst::thenLabel>(ref<Label>) + lit<","> +
      assign<&ast::CondBrInst::elseLabel>(ref<Label>);
  struct SwitchCase
      : rule<assign<&ast::SwitchCase::value>(ref<TypedValue>) + lit<","> +
             assign<&ast::SwitchCase::target>(ref<Label>)> {};
  static constexpr auto SwitchInstBody =
      kw<"switch"> + assign<&ast::SwitchInst::value>(ref<TypedValue>) +
      lit<","> + assign<&ast::SwitchInst::defaultLabel>(ref<Label>) + lit<"["> +
      many(append<&ast::SwitchInst::cases>(ref<SwitchCase>)) + lit<"]">;
  static constexpr auto IndirectBrInstBody =
      kw<"indirectbr"> +
      assign<&ast::IndirectBrInst::address>(ref<TypedValue>) + lit<","> +
      lit<"["> +
      many(append<&ast::IndirectBrInst::targets>(ref<Label>), lit<",">) +
      lit<"]">;
  static constexpr auto ResumeInstBody =
      assign<&ast::GenericInst::op>(kw<"resume">) +
      append<&ast::GenericInst::operands>(ref<TypedValue>);

  static constexpr auto UnwindTarget =
      flag<&ast::GenericInst::toCaller>(kw<"to"> + kw<"caller">)  //
      | append<&ast::GenericInst::labels>(ref<Label>);

  static constexpr auto CatchRetInstBody =
      assign<&ast::GenericInst::op>(kw<"catchret">) + kw<"from"> +
      append<&ast::GenericInst::operands>(ref<BareValue>) + kw<"to"> +
      append<&ast::GenericInst::labels>(ref<Label>);
  static constexpr auto CleanupRetInstBody =
      assign<&ast::GenericInst::op>(kw<"cleanupret">) + kw<"from"> +
      append<&ast::GenericInst::operands>(ref<BareValue>) + kw<"unwind"> +
      UnwindTarget;
  static constexpr auto UnreachableInstBody =
      assign<&ast::GenericInst::op>(kw<"unreachable">);
  static constexpr auto Handlers =
      some(append<&ast::GenericInst::labels>(ref<Label>), lit<",">);
  static constexpr auto CatchSwitchInstBody =
      assign<&ast::GenericInst::op>(kw<"catchswitch">) + kw<"within"> +
      assign<&ast::GenericInst::withinToken>(kw<"none"> | ref<LOCAL_IDENT>) +
      lit<"["> + Handlers + lit<"]"> + kw<"unwind"> + UnwindTarget;

  static constexpr auto InvokeInstBody =
      assign<&ast::CallInst::kind>(kw<"invoke">) +
      option(assign<&ast::CallInst::callingConv>(ref<CallingConv>)) +
      many(append<&ast::CallInst::returnAttrs>(ReturnAttribute)) +
      option(kw<"addrspace"> + lit<"("> +
             assign<&ast::CallInst::addrSpace>(ref<INT_LIT>) + lit<")">) +
      assign<&ast::CallInst::type>(ref<Type>) +
      assign<&ast::CallInst::callee>(ref<Value>) + lit<"("> +
      ArgList<&ast::CallInst::args> + lit<")"> +
      many(append<&ast::CallInst::funcAttrs>(FuncAttribute)) +
      Bundles<&ast::CallInst::bundles> + kw<"to"> +
      assign<&ast::CallInst::toLabel>(ref<Label>) + kw<"unwind"> +
      assign<&ast::CallInst::unwindLabel>(ref<Label>);
  static constexpr auto CallBrInstBody =
      assign<&ast::CallInst::kind>(kw<"callbr">) +
      option(assign<&ast::CallInst::callingConv>(ref<CallingConv>)) +
      many(append<&ast::CallInst::returnAttrs>(ReturnAttribute)) +
      option(kw<"addrspace"> + lit<"("> +
             assign<&ast::CallInst::addrSpace>(ref<INT_LIT>) + lit<")">) +
      assign<&ast::CallInst::type>(ref<Type>) +
      assign<&ast::CallInst::callee>(ref<Value>) + lit<"("> +
      ArgList<&ast::CallInst::args> + lit<")"> +
      many(append<&ast::CallInst::funcAttrs>(FuncAttribute)) +
      Bundles<&ast::CallInst::bundles> + kw<"to"> +
      assign<&ast::CallInst::toLabel>(ref<Label>) + lit<"["> +
      many(append<&ast::CallInst::indirectLabels>(ref<Label>), lit<",">) +
      lit<"]">;

  struct DebugRecord
      : rule<assign<&ast::DebugRecord::kind>(ref<DEBUG_RECORD>) + lit<"("> +
             many(append<&ast::DebugRecord::args>(NamedFieldValue), lit<",">) +
             lit<")">> {};
  struct Instruction
      : rule<many(append<&ast::Instruction::debugRecords>(ref<DebugRecord>)) +
             option(assign<&ast::Instruction::result>(ref<LOCAL_IDENT>) +
                    lit<"=">) +
             (create<ast::GenericInst>(ValueInstructionAlt) |
              create<ast::PhiInst>(PhiInstBody) |
              create<ast::CallInst>(CallInstBody) |
              create<ast::GenericInst>(InstStore | InstFence)) +
             MdAttachments<&ast::Instruction::metadata>> {};
  struct Terminator
      : rule<many(append<&ast::Instruction::debugRecords>(ref<DebugRecord>)) +
             option(assign<&ast::Instruction::result>(ref<LOCAL_IDENT>) +
                    lit<"=">) +
             (create<ast::GenericInst>(CatchSwitchInstBody) |
              create<ast::CallInst>(InvokeInstBody) |
              create<ast::CallInst>(CallBrInstBody) |
              create<ast::RetInst>(RetInstBody) |
              create<ast::CondBrInst>(CondBrInstBody) |
              create<ast::BrInst>(BrInstBody) |
              create<ast::SwitchInst>(SwitchInstBody) |
              create<ast::IndirectBrInst>(IndirectBrInstBody) |
              create<ast::GenericInst>(ResumeInstBody) |
              create<ast::GenericInst>(CatchRetInstBody) |
              create<ast::GenericInst>(CleanupRetInstBody) |
              create<ast::GenericInst>(UnreachableInstBody)) +
             MdAttachments<&ast::Instruction::metadata>> {};

  struct BasicBlock
      : rule<option(assign<&ast::BasicBlock::label>(ref<LABEL_IDENT>)) +
             many(append<&ast::BasicBlock::instructions>(ref<Instruction>)) +
             assign<&ast::BasicBlock::terminator>(ref<Terminator>)> {};

  struct UseListOrder
      : rule<kw<"uselistorder"> +
             assign<&ast::UseListOrder::value>(ref<TypedValue>) + lit<","> +
             lit<"{"> +
             some(append<&ast::UseListOrder::order>(ref<INT_LIT>), lit<",">) +
             lit<"}">> {};
  struct UseListOrderBB
      : rule<kw<"uselistorder_bb"> +
             assign<&ast::UseListOrderBB::func>(ref<GLOBAL_IDENT>) + lit<","> +
             assign<&ast::UseListOrderBB::block>(ref<LOCAL_IDENT>) + lit<","> +
             lit<"{"> +
             some(append<&ast::UseListOrderBB::order>(ref<INT_LIT>), lit<",">) +
             lit<"}">> {};

  struct FuncBody
      : rule<lit<"{"> + some(append<&ast::FuncBody::blocks>(ref<BasicBlock>)) +
             many(append<&ast::FuncBody::useListOrders>(ref<UseListOrder>)) +
             lit<"}">> {};

  // ================= Top level =================
  static constexpr auto ExternalLinkageWord = kw<"extern_weak", "external">;
  static constexpr auto InternalLinkageWord =
      kw<"appending", "available_externally", "common", "internal", "linkonce",
         "linkonce_odr", "private", "weak", "weak_odr">;
  static constexpr auto LinkageWord = InternalLinkageWord | ExternalLinkageWord;
  static constexpr auto PreemptionWord = kw<"dso_local", "dso_preemptable">;
  static constexpr auto VisibilityWord = kw<"default", "hidden", "protected">;
  static constexpr auto DllStorageClassWord = kw<"dllexport", "dllimport">;
  static constexpr auto TlsModelWord =
      kw<"initialexec", "localdynamic", "localexec">;
  static constexpr auto UnnamedAddrWord =
      kw<"local_unnamed_addr", "unnamed_addr">;

  template <auto FlagMember, auto ModelMember>
  static constexpr auto ThreadLocalOpt =
      option(flag<FlagMember>(kw<"thread_local">) +
             option(lit<"("> + assign<ModelMember>(TlsModelWord) + lit<")">));

  struct SourceFilename
      : rule<kw<"source_filename"> + lit<"="> +
             assign<&ast::SourceFilename::text>(ref<STRING_LIT>)> {};
  struct TargetDef
      : rule<(kw<"target"> + assign<&ast::TargetDef::kind>(kw<"datalayout">) +
              lit<"="> + assign<&ast::TargetDef::text>(ref<STRING_LIT>))  //
             | (kw<"target"> + assign<&ast::TargetDef::kind>(kw<"triple">) +
                lit<"="> + assign<&ast::TargetDef::text>(ref<STRING_LIT>))> {};
  struct AsmProperty : rule<assign<&ast::AsmProperty::name>(ref<FIELD_NAME>) +
                            assign<&ast::AsmProperty::value>(ref<STRING_LIT>)> {
  };
  struct ModuleAsm
      : rule<kw<"module"> + kw<"asm"> +
             option(lit<"("> +
                    many(append<&ast::ModuleAsm::properties>(ref<AsmProperty>),
                         lit<",">) +
                    lit<")">) +
             some(append<&ast::ModuleAsm::lines>(ref<STRING_LIT>))> {};
  struct TypeDef
      : rule<assign<&ast::TypeDef::name>(ref<LOCAL_IDENT>) + lit<"="> +
             kw<"type"> + assign<&ast::TypeDef::type>(ref<Type>)> {};
  struct ComdatDef
      : rule<assign<&ast::ComdatDef::name>(ref<COMDAT_NAME>) + lit<"="> +
             kw<"comdat"> +
             assign<&ast::ComdatDef::kind>(kw<"any", "exactmatch", "largest",
                                              "nodeduplicate", "samesize">)> {};

  struct GlobalVarDecl
      : rule<assign<&ast::GlobalVar::name>(ref<GLOBAL_IDENT>) + lit<"="> +
             assign<&ast::GlobalVar::linkage>(ExternalLinkageWord) +
             option(assign<&ast::GlobalVar::preemption>(PreemptionWord)) +
             option(assign<&ast::GlobalVar::visibility>(VisibilityWord)) +
             option(assign<&ast::GlobalVar::dllStorageClass>(
                 DllStorageClassWord)) +
             ThreadLocalOpt<&ast::GlobalVar::threadLocal,
                            &ast::GlobalVar::tlsModel> +
             option(assign<&ast::GlobalVar::unnamedAddr>(UnnamedAddrWord)) +
             option(kw<"addrspace"> + lit<"("> +
                    assign<&ast::GlobalVar::addrSpace>(ref<INT_LIT>) +
                    lit<")">) +
             option(flag<&ast::GlobalVar::externallyInitialized>(
                 kw<"externally_initialized">)) +
             assign<&ast::GlobalVar::immutable>(kw<"constant", "global">) +
             assign<&ast::GlobalVar::type>(ref<Type>) +
             many(lit<","> + append<&ast::GlobalVar::fields>(GlobalField)) +
             MdAttachments<&ast::GlobalVar::metadata> +
             many(append<&ast::GlobalVar::funcAttrs>(FuncAttribute))> {};
  struct GlobalVarDef
      : rule<assign<&ast::GlobalVar::name>(ref<GLOBAL_IDENT>) + lit<"="> +
             option(assign<&ast::GlobalVar::linkage>(InternalLinkageWord)) +
             option(assign<&ast::GlobalVar::preemption>(PreemptionWord)) +
             option(assign<&ast::GlobalVar::visibility>(VisibilityWord)) +
             option(assign<&ast::GlobalVar::dllStorageClass>(
                 DllStorageClassWord)) +
             ThreadLocalOpt<&ast::GlobalVar::threadLocal,
                            &ast::GlobalVar::tlsModel> +
             option(assign<&ast::GlobalVar::unnamedAddr>(UnnamedAddrWord)) +
             option(kw<"addrspace"> + lit<"("> +
                    assign<&ast::GlobalVar::addrSpace>(ref<INT_LIT>) +
                    lit<")">) +
             option(flag<&ast::GlobalVar::externallyInitialized>(
                 kw<"externally_initialized">)) +
             assign<&ast::GlobalVar::immutable>(kw<"constant", "global">) +
             assign<&ast::GlobalVar::type>(ref<Type>) +
             assign<&ast::GlobalVar::initializer>(ref<Constant>) +
             many(lit<","> + append<&ast::GlobalVar::fields>(GlobalField)) +
             MdAttachments<&ast::GlobalVar::metadata> +
             many(append<&ast::GlobalVar::funcAttrs>(FuncAttribute))> {};

  struct IndirectSymbol
      : rule<assign<&ast::IndirectSymbol::name>(ref<GLOBAL_IDENT>) + lit<"="> +
             option(assign<&ast::IndirectSymbol::linkage>(LinkageWord)) +
             option(assign<&ast::IndirectSymbol::preemption>(PreemptionWord)) +
             option(assign<&ast::IndirectSymbol::visibility>(VisibilityWord)) +
             option(assign<&ast::IndirectSymbol::dllStorageClass>(
                 DllStorageClassWord)) +
             ThreadLocalOpt<&ast::IndirectSymbol::threadLocal,
                            &ast::IndirectSymbol::tlsModel> +
             option(
                 assign<&ast::IndirectSymbol::unnamedAddr>(UnnamedAddrWord)) +
             assign<&ast::IndirectSymbol::kind>(kw<"alias", "ifunc">) +
             assign<&ast::IndirectSymbol::type>(ref<Type>) + lit<","> +
             assign<&ast::IndirectSymbol::target>(ref<TypedValue> |
                                                  ConstantExprAlt) +
             many(lit<","> + kw<"partition"> +
                  append<&ast::IndirectSymbol::partitions>(ref<STRING_LIT>)) +
             MdAttachments<&ast::IndirectSymbol::metadata>> {};

  struct FuncHeader
      : rule<option(assign<&ast::FuncHeader::linkage>(LinkageWord)) +
             option(assign<&ast::FuncHeader::preemption>(PreemptionWord)) +
             option(assign<&ast::FuncHeader::visibility>(VisibilityWord)) +
             option(assign<&ast::FuncHeader::dllStorageClass>(
                 DllStorageClassWord)) +
             option(assign<&ast::FuncHeader::callingConv>(ref<CallingConv>)) +
             many(append<&ast::FuncHeader::returnAttrs>(ReturnAttribute)) +
             assign<&ast::FuncHeader::returnType>(ref<Type>) +
             assign<&ast::FuncHeader::name>(ref<GLOBAL_IDENT>) + lit<"("> +
             assign<&ast::FuncHeader::params>(ref<Params>) + lit<")"> +
             option(assign<&ast::FuncHeader::unnamedAddr>(UnnamedAddrWord)) +
             option(kw<"addrspace"> + lit<"("> +
                    assign<&ast::FuncHeader::addrSpace>(ref<INT_LIT>) +
                    lit<")">) +
             many(append<&ast::FuncHeader::fields>(FuncHdrField))> {};

  struct FuncDecl
      : rule<kw<"declare"> +
             many(append<&ast::FuncDecl::metadata>(ref<MdAttachment>)) +
             assign<&ast::FuncDecl::header>(ref<FuncHeader>)> {};
  struct FuncDef
      : rule<kw<"define"> + assign<&ast::FuncDef::header>(ref<FuncHeader>) +
             many(append<&ast::FuncDef::metadata>(ref<MdAttachment>)) +
             assign<&ast::FuncDef::body>(ref<FuncBody>)> {};

  struct AttrGroupDef
      : rule<kw<"attributes"> +
             assign<&ast::AttrGroupDef::id>(ref<ATTR_GROUP_ID>) + lit<"="> +
             lit<"{"> +
             some(append<&ast::AttrGroupDef::attrs>(GroupAttribute)) +
             lit<"}">> {};

  struct NamedMetadataDef
      : rule<assign<&ast::NamedMetadataDef::name>(ref<METADATA_NAME>) +
             lit<"="> + lit<"!"> + lit<"{"> +
             many(append<&ast::NamedMetadataDef::nodes>(MdNode), lit<",">) +
             lit<"}">> {};
  struct MetadataDef
      : rule<assign<&ast::MetadataDef::id>(ref<METADATA_ID>) + lit<"="> +
             option(flag<&ast::MetadataDef::distinct>(kw<"distinct">)) +
             assign<&ast::MetadataDef::value>(ref<MdTuple> |
                                              ref<SpecializedMdNode>)> {};

  struct SummaryValue;
  struct SummaryField
      : rule<assign<&ast::SummaryField::name>(ref<WORD>) + lit<":"> +
             assign<&ast::SummaryField::value>(ref<SummaryValue>)> {};
  struct SummaryValue
      : rule<((flag<&ast::SummaryValue::grouped>(lit<"(">) +
               many(append<&ast::SummaryValue::elements>(ref<SummaryField> |
                                                         ref<SummaryValue>),
                    lit<",">) +
               lit<")">) |
              some(append<&ast::SummaryValue::atoms>(
                  ref<WORD> | ref<INT_LIT> | ref<STRING_LIT> | ref<SUMMARY_ID> |
                  ref<GLOBAL_IDENT> | ref<LOCAL_IDENT>)))> {};
  struct SummaryEntry
      : rule<assign<&ast::SummaryEntry::id>(ref<SUMMARY_ID>) + lit<"="> +
             assign<&ast::SummaryEntry::definition>(ref<SummaryField>)> {};
  static constexpr auto TopLevelEntityAlt =
      ref<SummaryEntry> | ref<SourceFilename> | ref<TargetDef> |
      ref<ModuleAsm> | ref<TypeDef> | ref<ComdatDef> | ref<GlobalVarDecl> |
      ref<GlobalVarDef> | ref<IndirectSymbol> | ref<FuncDecl> | ref<FuncDef> |
      ref<AttrGroupDef> | ref<NamedMetadataDef> | ref<MetadataDef> |
      ref<UseListOrder> | ref<UseListOrderBB>;

  struct Module
      : rule<many(append<&ast::Module::entities>(TopLevelEntityAlt))> {};

  using entry = Module;
  using ignored = WS;
  using hidden = list<COMMENT, BLOCK_COMMENT>;
};

}  // namespace llvmir
