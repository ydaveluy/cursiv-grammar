// The rust language: its grammar.
#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "rust/ast.hpp"

namespace rust {

struct Rust : cursiv::GrammarSpec {
  // Trivia.
  struct WS
      : terminal<some(cr<R"( \t\n\r\v\f)"> | lit<"\u0085"> | lit<"\u200e"> |
                      lit<"\u200f"> | lit<"\u2028"> | lit<"\u2029">)> {};
  struct LINE_COMMENT
      : terminal<(lit<"//"> + (cr<R"(^/!\n)"> | lit<"//">)+many(cr<R"(^\n)">)) |
                 lit<"//">> {};
  // Matches `/*!`/`/**` too: `!`/`*` right after the opener are ordinary
  // content to the counter, which only tracks `/*` against `*/`.
  struct BLOCK_COMMENT
      : terminal<lit<"/*"> +
                 many(ref<BLOCK_COMMENT> | (!lit<"/*"> + !lit<"*/"> + any)) +
                 lit<"*/">> {};
  struct INNER_LINE_DOC : terminal<lit<"//!"> + many(cr<R"(^\n)">)> {};
  struct OUTER_LINE_DOC
      : terminal<lit<"///"> + option(cr<R"(^/\n)"> + many(cr<R"(^\n)">))> {};
  static constexpr auto ShebangTrivia =
      many(ref<WS> | ref<LINE_COMMENT> |
           (!(lit<"/*!"> | (lit<"/**"> + !cr<"*/">)) + ref<BLOCK_COMMENT>));
  struct SHEBANG
      : terminal<lit<"#!"> + !(ShebangTrivia + lit<"[">)+many(cr<R"(^\n)">)> {};

  static constexpr auto ReservedKeyword =
      kw<"as", "break", "const", "continue", "crate", "else", "enum", "extern",
         "false", "fn", "for", "if", "impl", "in", "let", "loop", "match",
         "mod", "move", "mut", "pub", "ref", "return", "self", "Self", "static",
         "struct", "super", "trait", "true", "type", "unsafe", "use", "where",
         "while", "async", "await", "dyn", "abstract", "become", "box", "do",
         "final", "macro", "override", "priv", "typeof", "unsized", "virtual",
         "yield", "try", "gen">;
  static constexpr auto ReservedRaw =
      lit<"r#"> + kw<"crate", "self", "Self", "super", "_">;
  static constexpr auto IdentBody = (uc::XID_Start + many(uc::XID_Continue)) |
                                    (lit<"_"> + some(uc::XID_Continue));
  struct NON_KEYWORD_IDENTIFIER
      : terminal<!ReservedKeyword + !ReservedRaw + IdentBody> {};
  struct RAW_IDENTIFIER : terminal<!ReservedRaw + lit<"r#"> + IdentBody> {};
  // `macro_rules` is a weak keyword: spelled once, read both as itself and
  // as a plain identifier -- what follows decides.
  static constexpr auto Identifier =
      ref<NON_KEYWORD_IDENTIFIER> | ref<RAW_IDENTIFIER> | kw<"macro_rules">;
  struct LIFETIME_OR_LABEL : terminal<lit<"'"> + IdentBody> {};

  // Literals.
  struct LITERAL_SUFFIX
      : terminal<(uc::XID_Start | lit<"_">)+many(uc::XID_Continue)> {};
  static constexpr auto SUFFIX = ref<LITERAL_SUFFIX>;
  static constexpr auto HEX_DIGIT = cr<"0-9a-fA-F">;
  static constexpr auto QUOTE_ESCAPE = lit<"\\"> + cr<R"('")">;
  static constexpr auto ASCII_ESCAPE =
      (lit<"\\x"> + cr<"0-7"> + HEX_DIGIT) | (lit<"\\"> + cr<R"(nrt\\0)">);
  static constexpr auto UNICODE_ESCAPE =
      lit<"\\u{"> + some(HEX_DIGIT | lit<"_">) + lit<"}">;
  static constexpr auto ESC_NEWLINE = lit<"\\"> + option(lit<"\r">) + lit<"\n">;
  struct CHAR_LIT : terminal<lit<"'"> +
                             (QUOTE_ESCAPE | ASCII_ESCAPE | UNICODE_ESCAPE |
                              ~cr<R"('\\\n\r\t)">)+lit<"'"> +
                             option(SUFFIX)> {};
  struct STRING_LIT
      : terminal<lit<"\""> +
                 many(QUOTE_ESCAPE | ASCII_ESCAPE | UNICODE_ESCAPE |
                      ESC_NEWLINE | cr<R"(^"\\)">) +
                 lit<"\""> + option(SUFFIX)> {};
  struct RawTag {};
  struct RAW_STRING_LIT
      : terminal<through(lit<"r"> + mark<RawTag>(many(cr<"#">)) + lit<"\"">,
                         lit<"\""> + same<RawTag>) +
                 option(SUFFIX)> {};
  static constexpr auto BYTE_ESCAPE =
      (lit<"\\x"> + HEX_DIGIT + HEX_DIGIT) | (lit<"\\"> + cr<R"(nrt\\0'")">);
  struct BYTE_LIT
      : terminal<lit<"b'"> +
                 (BYTE_ESCAPE | (!cr<R"('\x5c\r\n\t)"> + cr<R"(\x00-\x7f)">)) +
                 lit<"'"> + option(SUFFIX)> {};
  struct BYTE_STRING_LIT
      : terminal<lit<"b\""> +
                 many(BYTE_ESCAPE | ESC_NEWLINE |
                      (!cr<R"("\x5c\r)"> + cr<R"(\x00-\x7f)">)) +
                 lit<"\""> + option(SUFFIX)> {};
  struct RawByteTag {};
  struct RAW_BYTE_STRING_LIT
      : terminal<through(
                     lit<"br"> + mark<RawByteTag>(many(cr<"#">)) + lit<"\"">,
                     lit<"\""> + same<RawByteTag>) +
                 option(SUFFIX)> {};
  struct C_STRING_LIT
      : terminal<lit<"c\""> +
                 many(QUOTE_ESCAPE | BYTE_ESCAPE | UNICODE_ESCAPE |
                      ESC_NEWLINE | cr<R"(^"\\)">) +
                 lit<"\""> + option(SUFFIX)> {};
  struct RAW_C_STRING_LIT
      : terminal<through(lit<"cr"> + mark<RawTag>(many(cr<"#">)) + lit<"\"">,
                         lit<"\""> + same<RawTag>) +
                 option(SUFFIX)> {};

  static constexpr auto DEC_LITERAL = d + many(d | lit<"_">);
  struct INTEGER_LIT
      : terminal<((lit<"0x"> + many(lit<"_">) + HEX_DIGIT +
                   many(HEX_DIGIT | lit<"_">)) |
                  (lit<"0o"> + many(lit<"_">) + cr<"0-7"> + many(cr<"0-7_">)) |
                  (lit<"0b"> + many(lit<"_">) + cr<"01"> + many(cr<"01_">)) |
                  DEC_LITERAL) +
                 option(SUFFIX)> {};
  static constexpr auto FLOAT_EXPONENT =
      cr<"eE"> + option(cr<"+-">) + many(lit<"_">) + DEC_LITERAL;
  // Digits with only a suffix are an INTEGER_LIT, `1f32` too. A trailing dot
  // belongs to the float only before neither a name nor a dot.
  struct FLOAT_LIT
      : terminal<DEC_LITERAL + (lit<".", !(cr<"._"> | uc::XID_Start)> |
                                (lit<"."> + DEC_LITERAL +
                                 option(FLOAT_EXPONENT) + option(SUFFIX)) |
                                (FLOAT_EXPONENT + option(SUFFIX)))> {};

  // Punctuation. Lt/Gt stay single-char, guarded against `=`: nested
  // generics close on two single `>`, so `<<`/`>>` are never their own
  // token -- shift is a hand-rolled pair below (ShlOp/ShrOp).
  struct LT : terminal<as<ast::Operator::lt>(lit<"<", !cr<"=">>)> {};
  struct GT : terminal<as<ast::Operator::gt>(lit<">", !cr<"=">>)> {};
  struct STAR : terminal<as<ast::Operator::multiply>(lit<"*", !cr<"=">>)> {};
  struct MINUS : terminal<as<ast::Operator::subtract>(lit<"-", !cr<"=>">>)> {};
  struct AND : terminal<as<ast::Operator::bit_and>(lit<"&", !cr<"&=">>)> {};
  struct ANDAND : terminal<as<ast::Operator::and_and>(lit<"&&">)> {};
  struct OROR : terminal<as<ast::Operator::or_or>(lit<"||">)> {};
  struct EQ : terminal<as<ast::Operator::assign>(lit<"=", !cr<"=>">>)> {};
  // Shift punctuation is adjacent; generic closing > tokens remain separate
  // grammar reads and can still have whitespace between them.
  struct ShlOp : rule<as<ast::Operator::shl>(ref<LT> + gap::none + ref<LT>)> {};
  struct ShrOp : rule<as<ast::Operator::shr>(ref<GT> + gap::none + ref<GT>)> {};

  struct DOT : terminal<lit<".", !cr<".">>> {};
  struct DOTDOT : terminal<lit<"..", !cr<".=">>> {};
  struct DOTDOTDOT : terminal<lit<"...">> {};
  struct DOTDOTEQ : terminal<lit<"..=">> {};
  struct PATHSEP : terminal<lit<"::">> {};
  struct RARROW : terminal<lit<"->">> {};
  struct FATARROW : terminal<lit<"=>">> {};
  struct QUESTIONMARK : terminal<lit<"?">> {};
  struct ATSIGN : terminal<lit<"@">> {};
  // Unguarded: NON_KEYWORD_IDENTIFIER's `_`-prefixed branch needs a
  // continuation char, so it always outlengths a bare `_` where it applies.
  struct UNDERSCORE : terminal<lit<"_">> {};

  static constexpr auto AnyKeyword = ReservedKeyword | kw<"union">;
  static constexpr auto AnyPunct =
      ref<LT> | ref<GT> | as<ast::Operator::le>(lit<"<=">) |
      as<ast::Operator::ge>(lit<">=">) | as<ast::Operator::eq>(lit<"==">) |
      as<ast::Operator::ne>(lit<"!=">) | ref<STAR> |
      as<ast::Operator::divide>(lit<"/", !cr<"=/*">>) |
      as<ast::Operator::remainder>(lit<"%", !cr<"=">>) |
      as<ast::Operator::add>(lit<"+", !cr<"=">>) | ref<MINUS> | ref<AND> |
      as<ast::Operator::bit_xor>(lit<"^", !cr<"=">>) |
      as<ast::Operator::bit_or>(lit<"|">) | ref<ANDAND> | ref<OROR> | ref<EQ> |
      as<ast::Operator::add_assign>(lit<"+=">) |
      as<ast::Operator::sub_assign>(lit<"-=">) |
      as<ast::Operator::mul_assign>(lit<"*=">) |
      as<ast::Operator::div_assign>(lit<"/=">) |
      as<ast::Operator::rem_assign>(lit<"%=">) |
      as<ast::Operator::bitxor_assign>(lit<"^=">) |
      as<ast::Operator::bitand_assign>(lit<"&=">) |
      as<ast::Operator::bitor_assign>(lit<"|=">) |
      as<ast::Operator::shl_assign>(lit<"<<=">) |
      as<ast::Operator::shr_assign>(lit<">>=">) | ref<DOT> | ref<DOTDOT> |
      ref<DOTDOTDOT> | ref<DOTDOTEQ> | lit<","> | lit<";"> | lit<":"> |
      ref<PATHSEP> | ref<RARROW> | ref<FATARROW> | ref<QUESTIONMARK> |
      ref<ATSIGN> | lit<"#"> | lit<"!", !cr<"=">> | ref<UNDERSCORE>;
  static constexpr auto MacroToken =
      AnyKeyword | Identifier | lit<"'_"> | lit<"$crate"> |
      ref<LIFETIME_OR_LABEL> | ref<CHAR_LIT> | ref<STRING_LIT> |
      ref<RAW_STRING_LIT> | ref<BYTE_LIT> | ref<BYTE_STRING_LIT> |
      ref<RAW_BYTE_STRING_LIT> | ref<C_STRING_LIT> | ref<RAW_C_STRING_LIT> |
      ref<INTEGER_LIT> | ref<FLOAT_LIT> | AnyPunct | lit<"$">;

  // A token tree preserves every leaf and nested delimiter. Macro expansion
  // and the matcher/transcriber split remain later semantic operations.
  static constexpr auto raw_macro_token = [](std::string_view text) {
    return text;
  };
  struct MacroTokenRule : rule<as<raw_macro_token>(MacroToken)> {};
  struct TokenTree;
  static constexpr auto TokenTrees =
      many(append<&ast::TokenTree::children>(ref<TokenTree>));
  struct BraceTokenTree
      : rule<assign<&ast::TokenTree::open>(lit<"{">) + TokenTrees + lit<"}">> {
  };
  struct GroupTokenTree
      : rule<(assign<&ast::TokenTree::open>(lit<"(">) + TokenTrees + lit<")">) |
             (assign<&ast::TokenTree::open>(lit<"[">) + TokenTrees +
              lit<"]">)> {};
  struct DelimTokenTree : rule<ref<BraceTokenTree> | ref<GroupTokenTree>> {};
  struct TokenTree : rule<assign<&ast::TokenTree::token>(ref<MacroTokenRule>) |
                          ref<DelimTokenTree>> {};

  // Forward declarations: the grammar is heavily mutually recursive.
  struct Expression;
  struct BlockLike;
  struct ExpressionWithBlock;
  struct BlockExpr;
  struct Statement;
  struct IfLetExpr;
  struct Type;
  struct TypeNoBounds;
  struct Pattern;
  struct PatternNoTopAlt;
  struct LiteralExpr;
  struct Item;

  static constexpr auto Lifetime =
      ref<LIFETIME_OR_LABEL> | lit<"'static"> | lit<"'_">;

  // Paths and generics.
  struct SimplePathSegment
      : rule<assign<&ast::PathSegment::name>(
            Identifier | kw<"super", "self", "crate"> | lit<"$crate">)> {};
  struct SimplePath
      : rule<option(flag<&ast::Path::leadingSep>(ref<PATHSEP>)) +
             some(append<&ast::Path::segments>(ref<SimplePathSegment>),
                  ref<PATHSEP>)> {};

  static constexpr auto PathIdentSegmentName =
      Identifier | kw<"super", "self", "Self", "crate"> | lit<"$crate">;

  struct GenericArg;
  struct GenericArgs
      : rule<lit<"<"> +
             many(append<&ast::GenericArgs::args>(ref<GenericArg>), lit<",">,
                  trailing) +
             ref<GT>> {};

  struct PathExprSegment
      : rule<assign<&ast::PathSegment::name>(PathIdentSegmentName) +
             option(ref<PATHSEP> +
                    assign<&ast::PathSegment::args>(ref<GenericArgs>))> {};
  struct PathInExpression
      : rule<option(flag<&ast::Path::leadingSep>(ref<PATHSEP>)) +
             some(append<&ast::Path::segments>(ref<PathExprSegment>),
                  ref<PATHSEP>)> {};

  // A path-fn-sugar tail (`Fn(A, B) -> C`) writes into the SAME PathSegment
  // this rule builds, so it is inlined rather than a rule of its own: a
  // separate rule would reduce to its own node, out of reach of this one.
  struct TypePathSegment
      : rule<assign<&ast::PathSegment::name>(PathIdentSegmentName) +
             option(ref<PATHSEP>) +
             option(
                 assign<&ast::PathSegment::args>(ref<GenericArgs>) |
                 (lit<"("> +
                  many(append<&ast::PathSegment::fnSugarParams>(ref<Type>),
                       lit<",">, trailing) +
                  lit<")"> +
                  option(ref<RARROW> + assign<&ast::PathSegment::fnSugarReturn>(
                                           ref<TypeNoBounds>))))> {};
  struct TypePath
      : rule<option(flag<&ast::Path::leadingSep>(ref<PATHSEP>)) +
             some(append<&ast::Path::segments>(ref<TypePathSegment>),
                  ref<PATHSEP>)> {};

  struct QualifiedPathInExpression
      : rule<lit<"<"> + assign<&ast::Path::qualifierType>(ref<Type>) +
             option(kw<"as"> +
                    assign<&ast::Path::qualifierTrait>(ref<TypePath>)) +
             ref<GT> +
             some(ref<PATHSEP> +
                  append<&ast::Path::segments>(ref<PathExprSegment>))> {};
  struct QualifiedPathInType
      : rule<lit<"<"> + assign<&ast::Path::qualifierType>(ref<Type>) +
             option(kw<"as"> +
                    assign<&ast::Path::qualifierTrait>(ref<TypePath>)) +
             ref<GT> +
             some(ref<PATHSEP> +
                  append<&ast::Path::segments>(ref<TypePathSegment>))> {};

  // rustc starts an unambiguous const argument at a block, literal or minus.
  // A bare path such as N is syntactically a type argument until resolution.
  struct GenericConstExpr
      : rule<ref<BlockExpr> | ref<LiteralExpr> |
             (assign<&ast::UnaryExpr::op>(lit<"-">) +
              assign<&ast::UnaryExpr::operand>(ref<LiteralExpr>))> {};
  struct GenericArg
      : rule<(assign<&ast::BindingArg::name>(Identifier) + ref<EQ> +
              assign<&ast::BindingArg::type>(ref<Type>)) |
             assign<&ast::LifetimeArg::name>(Lifetime) |
             assign<&ast::ConstArg::value>(ref<GenericConstExpr>) |
             assign<&ast::TypeArg::type>(ref<Type>)> {};

  // Attributes and visibility. `literalArg` is text: the `= literal` form
  // reads the literal as bare terminals, not `ref<LiteralExpr>`, which
  // builds a node.
  static constexpr auto AttrLiteral =
      kw<"true", "false"> | ref<CHAR_LIT> | ref<STRING_LIT> |
      ref<RAW_STRING_LIT> | ref<BYTE_LIT> | ref<BYTE_STRING_LIT> |
      ref<RAW_BYTE_STRING_LIT> | ref<C_STRING_LIT> | ref<RAW_C_STRING_LIT> |
      ref<INTEGER_LIT> | ref<FLOAT_LIT>;
  struct OuterAttribute
      : rule<lit<"#"> + lit<"["> +
             assign<&ast::Attribute::path>(ref<SimplePath>) +
             option(
                 assign<&ast::Attribute::tokens>(ref<DelimTokenTree>) |
                 (ref<EQ> + assign<&ast::Attribute::literalArg>(AttrLiteral))) +
             lit<"]">> {};
  struct InnerAttribute
      : rule<lit<"#"> + lit<"!"> + lit<"["> +
             assign<&ast::Attribute::path>(ref<SimplePath>) +
             option(
                 assign<&ast::Attribute::tokens>(ref<DelimTokenTree>) |
                 (ref<EQ> + assign<&ast::Attribute::literalArg>(AttrLiteral))) +
             lit<"]">> {};

  struct Visibility
      : rule<kw<"pub"> +
             option(
                 lit<"("> +
                 (assign<&ast::Visibility::kind>(kw<"crate", "self", "super">) |
                  (assign<&ast::Visibility::kind>(kw<"in">) +
                   assign<&ast::Visibility::inPath>(ref<SimplePath>))) +
                 lit<")">)> {};

  // Trait bounds sit before generic params/where clauses, which reuse them.
  struct GenericParams;
  struct TraitBound
      : rule<(lit<"("> + option(flag<&ast::TraitBound::maybe>(lit<"?">)) +
              option(kw<"for"> + assign<&ast::TraitBound::forLifetimes>(
                                     ref<GenericParams>)) +
              assign<&ast::TraitBound::path>(ref<TypePath>) + lit<")">)  //
             | (option(flag<&ast::TraitBound::maybe>(lit<"?">)) +
                option(kw<"for"> + assign<&ast::TraitBound::forLifetimes>(
                                       ref<GenericParams>)) +
                assign<&ast::TraitBound::path>(ref<TypePath>))> {};
  static constexpr auto TraitBoundOrLifetime = ref<TraitBound> | Lifetime;

  // Generic parameters and where clauses. `genericParam`'s own leading
  // outerAttribute* also covers each leaf's per-alternative one.
  static constexpr auto LifetimeParamBody =
      assign<&ast::LifetimeParam::name>(ref<LIFETIME_OR_LABEL>) +
      option(lit<":"> +
             many(append<&ast::LifetimeParam::bounds>(Lifetime), lit<"+">));
  static constexpr auto TypeParamBody =
      assign<&ast::TypeParam::name>(Identifier) +
      option(lit<":"> +
             many(append<&ast::TypeParam::bounds>(TraitBoundOrLifetime),
                  lit<"+">)) +
      option(ref<EQ> + assign<&ast::TypeParam::defaultType>(ref<Type>));
  static constexpr auto ConstParamBody =
      kw<"const"> + assign<&ast::ConstParam::name>(Identifier) + lit<":"> +
      assign<&ast::ConstParam::type>(ref<Type>) +
      option(ref<EQ> + assign<&ast::ConstParam::defaultValue>(ref<Expression>));
  struct GenericParam
      : rule<many(append<&ast::GenericParam::attrs>(ref<OuterAttribute>)) +
             (create<ast::LifetimeParam>(LifetimeParamBody) |
              create<ast::TypeParam>(TypeParamBody) |
              create<ast::ConstParam>(ConstParamBody))> {};
  struct GenericParams
      : rule<lit<"<"> +
             many(append<&ast::GenericParams::params>(ref<GenericParam>),
                  lit<",">, trailing) +
             ref<GT>> {};

  struct LifetimeWhereItem
      : rule<assign<&ast::LifetimeWhereItem::lifetime>(Lifetime) + lit<":"> +
             many(append<&ast::LifetimeWhereItem::bounds>(Lifetime),
                  lit<"+">)> {};
  struct TypeBoundWhereItem
      : rule<option(kw<"for"> + assign<&ast::TypeBoundWhereItem::forLifetimes>(
                                    ref<GenericParams>)) +
             assign<&ast::TypeBoundWhereItem::type>(ref<Type>) + lit<":"> +
             many(
                 append<&ast::TypeBoundWhereItem::bounds>(TraitBoundOrLifetime),
                 lit<"+">)> {};
  struct WhereClauseItem
      : rule<ref<TypeBoundWhereItem> | ref<LifetimeWhereItem>> {};
  struct WhereClause
      : rule<kw<"where"> +
             many(append<&ast::WhereClause::items>(ref<WhereClauseItem>) +
                  lit<",">) +
             option(append<&ast::WhereClause::items>(ref<WhereClauseItem>))> {};

  // Types.
  struct ArrayOrSliceTy
      : rule<(lit<"["> + assign<&ast::ArrayTy::element>(ref<Type>) + lit<";"> +
              assign<&ast::ArrayTy::size>(ref<Expression>) + lit<"]">)  //
             | (lit<"["> + assign<&ast::SliceTy::element>(ref<Type>) +
                lit<"]">)> {};
  struct BareFnParam
      : rule<many(append<&ast::BareFnParam::attrs>(ref<OuterAttribute>)) +
             option(
                 assign<&ast::BareFnParam::name>(Identifier | ref<UNDERSCORE>) +
                 lit<":">) +
             assign<&ast::BareFnParam::type>(ref<Type>)> {};
  struct BareFnTy
      : rule<option(kw<"for"> +
                    assign<&ast::BareFnTy::forLifetimes>(ref<GenericParams>)) +
             option(flag<&ast::BareFnTy::isUnsafe>(kw<"unsafe">)) +
             option(flag<&ast::BareFnTy::isExtern>(kw<"extern">) +
                    option(assign<&ast::BareFnTy::abi>(ref<STRING_LIT>))) +
             kw<"fn"> + lit<"("> +
             option(some(append<&ast::BareFnTy::params>(ref<BareFnParam>),
                         lit<",">) +
                    option(lit<","> + option(flag<&ast::BareFnTy::variadic>(
                                          ref<DOTDOTDOT>)))) +
             lit<")"> +
             option(ref<RARROW> +
                    assign<&ast::BareFnTy::returnType>(ref<TypeNoBounds>))> {};
  struct ImplTraitTy
      : rule<kw<"impl"> +
             some(append<&ast::ImplTraitTy::bounds>(TraitBoundOrLifetime),
                  lit<"+">, trailing)> {};
  struct ImplTraitTyOneBound
      : rule<kw<"impl"> + append<&ast::ImplTraitTy::bounds>(ref<TraitBound>)> {
  };
  static constexpr auto TraitObjectRest =
      many(lit<"+"> +
           append<&ast::TraitObjectTy::bounds>(TraitBoundOrLifetime)) +
      option(lit<"+">);
  struct TraitObjectTy
      : rule<(flag<&ast::TraitObjectTy::isDyn>(kw<"dyn">) +
              append<&ast::TraitObjectTy::bounds>(TraitBoundOrLifetime) +
              TraitObjectRest) |
             (append<&ast::TraitObjectTy::bounds>(TraitBoundOrLifetime) +
              lit<"+"> +
              option(append<&ast::TraitObjectTy::bounds>(TraitBoundOrLifetime) +
                     TraitObjectRest)) |
             (append<&ast::TraitObjectTy::bounds>(
                  &(kw<"for"> | lit<"?">)+ref<TraitBound>) +
              !lit<"+">)> {};
  struct TraitObjectTyOneBound
      : rule<(flag<&ast::TraitObjectTy::isDyn>(kw<"dyn">) +
              append<&ast::TraitObjectTy::bounds>(ref<TraitBound>)) |
             append<&ast::TraitObjectTy::bounds>(
                 &(kw<"for"> | lit<"?">)+ref<TraitBound>)> {};

  struct TypeNoBounds
      : rule<(lit<"("> + assign<&ast::ParenTy::inner>(ref<Type>) + lit<")">)  //
             | ref<ImplTraitTyOneBound>                                       //
             | ref<TraitObjectTyOneBound>                                     //
             | assign<&ast::PathTy::path>(ref<QualifiedPathInType>)           //
             | assign<&ast::PathTy::path>(ref<TypePath>)                      //
             | (lit<"("> +
                option(append<&ast::TupleTy::elements>(ref<Type>) + lit<","> +
                       many(append<&ast::TupleTy::elements>(ref<Type>),
                            lit<",">, trailing)) +
                lit<")">)                      //
             | create<ast::NeverTy>(lit<"!">)  //
             | (ref<STAR> +
                (kw<"const"> | flag<&ast::RawPtrTy::isMut>(kw<"mut">)) +
                assign<&ast::RawPtrTy::inner>(ref<TypeNoBounds>))  //
             | (ref<AND> + option(assign<&ast::RefTy::lifetime>(Lifetime)) +
                option(flag<&ast::RefTy::isMut>(kw<"mut">)) +
                assign<&ast::RefTy::inner>(ref<TypeNoBounds>))  //
             | ref<ArrayOrSliceTy>                              //
             | create<ast::InferredTy>(ref<UNDERSCORE>)         //
             | ref<BareFnTy>                                    //
             | (assign<&ast::MacroTy::path>(ref<SimplePath>) + lit<"!"> +
                assign<&ast::MacroTy::tokens>(ref<DelimTokenTree>))> {};

  struct Type
      : rule<ref<ImplTraitTy> | ref<TraitObjectTy> | ref<TypeNoBounds>> {};

  // Patterns.
  struct RangePatBound
      : rule<(option(flag<&ast::RangePatBound::negative>(lit<"-">)) +
              assign<&ast::RangePatBound::text>(ref<CHAR_LIT> | ref<BYTE_LIT> |
                                                ref<INTEGER_LIT> |
                                                ref<FLOAT_LIT>))  //
             | assign<&ast::RangePatBound::path>(
                   ref<PathInExpression> | ref<QualifiedPathInExpression>)> {};
  struct LiteralPat
      : rule<option(flag<&ast::LiteralPat::negative>(lit<"-">)) +
             assign<&ast::LiteralPat::text>(
                 kw<"true", "false"> | ref<CHAR_LIT> | ref<BYTE_LIT> |
                 ref<STRING_LIT> | ref<RAW_STRING_LIT> | ref<BYTE_STRING_LIT> |
                 ref<RAW_BYTE_STRING_LIT> | ref<C_STRING_LIT> |
                 ref<RAW_C_STRING_LIT> | ref<INTEGER_LIT> | ref<FLOAT_LIT>)> {};
  struct IdentPat
      : rule<option(flag<&ast::IdentPat::isRef>(kw<"ref">)) +
             option(flag<&ast::IdentPat::isMut>(kw<"mut">)) +
             assign<&ast::IdentPat::name>(Identifier) +
             option(ref<ATSIGN> +
                    assign<&ast::IdentPat::subPattern>(ref<PatternNoTopAlt>))> {
  };
  struct StructPatField
      : rule<many(append<&ast::StructPatField::attrs>(ref<OuterAttribute>)) +
             ((assign<&ast::StructPatField::name>(ref<INTEGER_LIT>) + lit<":"> +
               assign<&ast::StructPatField::pattern>(ref<Pattern>))  //
              | (assign<&ast::StructPatField::name>(Identifier) + lit<":"> +
                 assign<&ast::StructPatField::pattern>(ref<Pattern>))  //
              | (option(flag<&ast::StructPatField::isRef>(kw<"ref">)) +
                 option(flag<&ast::StructPatField::isMut>(kw<"mut">)) +
                 assign<&ast::StructPatField::name>(Identifier)))> {};
  struct StructPat
      : rule<assign<&ast::StructPat::path>(ref<PathInExpression>) + lit<"{"> +
             option((some(append<&ast::StructPat::fields>(ref<StructPatField>),
                          lit<",">) +
                     option(lit<","> + option(flag<&ast::StructPat::hasRest>(
                                           ref<DOTDOT>))))  //
                    | flag<&ast::StructPat::hasRest>(ref<DOTDOT>)) +
             lit<"}">> {};
  struct TupleStructPat
      : rule<assign<&ast::TupleStructPat::path>(ref<PathInExpression>) +
             lit<"("> +
             many(append<&ast::TupleStructPat::elements>(ref<Pattern>),
                  lit<",">, trailing) +
             lit<")">> {};
  struct TuplePat
      : rule<lit<"("> +
             option(append<&ast::TuplePat::elements>(ref<Pattern>) + lit<","> +
                    many(append<&ast::TuplePat::elements>(ref<Pattern>),
                         lit<",">, trailing)) +
             lit<")">> {};
  struct SlicePat : rule<lit<"["> +
                         many(append<&ast::SlicePat::elements>(ref<Pattern>),
                              lit<",">, trailing) +
                         lit<"]">> {};

  struct RangePat
      : rule<(flag<&ast::RangePat::inclusive>(ref<DOTDOTEQ>) +
              assign<&ast::RangePat::end>(ref<RangePatBound>))  //
             | (assign<&ast::RangePat::start>(ref<RangePatBound>) +
                ((flag<&ast::RangePat::inclusive>(ref<DOTDOTEQ>) +
                  assign<&ast::RangePat::end>(ref<RangePatBound>))  //
                 | (flag<&ast::RangePat::obsolete>(ref<DOTDOTDOT>) +
                    assign<&ast::RangePat::end>(ref<RangePatBound>))  //
                 | (ref<DOTDOT> +
                    option(assign<&ast::RangePat::end>(ref<RangePatBound>))))) |
             (ref<DOTDOT> + assign<&ast::RangePat::end>(ref<RangePatBound>))> {
  };

  struct PatternWithoutRange
      : rule<ref<LiteralPat>                              //
             | create<ast::WildcardPat>(ref<UNDERSCORE>)  //
             | create<ast::RestPat>(ref<DOTDOT>)          //
             | (flag<&ast::RefPat::doubleRef>(ref<ANDAND>) +
                option(flag<&ast::RefPat::isMut>(kw<"mut">)) +
                assign<&ast::RefPat::inner>(ref<PatternWithoutRange>))  //
             | (ref<AND> + option(flag<&ast::RefPat::isMut>(kw<"mut">)) +
                assign<&ast::RefPat::inner>(ref<PatternWithoutRange>))  //
             | ref<StructPat>                                           //
             | ref<TupleStructPat>                                      //
             | ref<TuplePat>                                            //
             | (lit<"("> + assign<&ast::GroupedPat::inner>(ref<Pattern>) +
                lit<")">)     //
             | ref<SlicePat>  //
             | (assign<&ast::MacroPat::path>(ref<SimplePath>) + lit<"!"> +
                assign<&ast::MacroPat::tokens>(ref<DelimTokenTree>))  //
             | ref<IdentPat> |
             assign<&ast::PathPat::path>(ref<QualifiedPathInExpression>)  //
             | assign<&ast::PathPat::path>(ref<PathInExpression>)> {};

  struct PatternNoTopAlt : rule<ref<RangePat> | ref<PatternWithoutRange>> {};

  struct Pattern
      : rule<option(lit<"|">) +
             (create<ast::OrPat>(
                  append<&ast::OrPat::alternatives>(ref<PatternNoTopAlt>) +
                  some(lit<"|"> + append<&ast::OrPat::alternatives>(
                                      ref<PatternNoTopAlt>)))  //
              | ref<PatternNoTopAlt>)> {};

  // Expressions.
  struct LiteralExpr
      : rule<assign<&ast::LiteralExpr::text>(
            kw<"true", "false"> | ref<CHAR_LIT> | ref<STRING_LIT> |
            ref<RAW_STRING_LIT> | ref<BYTE_LIT> | ref<BYTE_STRING_LIT> |
            ref<RAW_BYTE_STRING_LIT> | ref<INTEGER_LIT> | ref<C_STRING_LIT> |
            ref<RAW_C_STRING_LIT> | ref<FLOAT_LIT>)> {};
  struct PathExpr
      : rule<assign<&ast::PathExpr::path>(ref<QualifiedPathInExpression>)  //
             | assign<&ast::PathExpr::path>(ref<PathInExpression>)> {};
  struct GroupedExpr
      : rule<lit<"("> +
             many(append<&ast::GroupedExpr::innerAttrs>(ref<InnerAttribute>)) +
             assign<&ast::GroupedExpr::inner>(ref<Expression>) + lit<")">> {};
  struct ArrayExpr
      : rule<(lit<"["> +
              many(append<&ast::ArrayExpr::innerAttrs>(ref<InnerAttribute>)) +
              assign<&ast::ArrayExpr::repeatValue>(ref<Expression>) + lit<";"> +
              assign<&ast::ArrayExpr::repeatCount>(ref<Expression>) +
              lit<"]">)  //
             | (lit<"["> +
                many(append<&ast::ArrayExpr::innerAttrs>(ref<InnerAttribute>)) +
                many(append<&ast::ArrayExpr::elements>(ref<Expression>),
                     lit<",">, trailing) +
                lit<"]">)> {};
  struct TupleExpr
      : rule<lit<"("> +
             many(append<&ast::TupleExpr::innerAttrs>(ref<InnerAttribute>)) +
             option(append<&ast::TupleExpr::elements>(ref<Expression>) +
                    lit<","> +
                    many(append<&ast::TupleExpr::elements>(ref<Expression>),
                         lit<",">, trailing)) +
             lit<")">> {};
  struct StructExprField
      : rule<many(append<&ast::StructExprField::attrs>(ref<OuterAttribute>)) +
             ((assign<&ast::StructExprField::name>(ref<INTEGER_LIT>) +
               lit<":"> +
               assign<&ast::StructExprField::value>(ref<Expression>))  //
              | (assign<&ast::StructExprField::name>(Identifier) + lit<":"> +
                 assign<&ast::StructExprField::value>(ref<Expression>))  //
              | assign<&ast::StructExprField::name>(Identifier))> {};
  struct StructExpr
      : rule<assign<&ast::StructExpr::path>(ref<PathInExpression>) + lit<"{"> +
             many(append<&ast::StructExpr::innerAttrs>(ref<InnerAttribute>)) +
             option(
                 (some(append<&ast::StructExpr::fields>(ref<StructExprField>),
                       lit<",">) +
                  option(lit<","> +
                         option(ref<DOTDOT> + assign<&ast::StructExpr::base>(
                                                  ref<Expression>))))  //
                 | (ref<DOTDOT> +
                    assign<&ast::StructExpr::base>(ref<Expression>))) +
             lit<"}">> {};
  struct ClosureParam
      : rule<many(append<&ast::ClosureParam::attrs>(ref<OuterAttribute>)) +
             assign<&ast::ClosureParam::pattern>(ref<PatternNoTopAlt>) +
             option(lit<":"> + assign<&ast::ClosureParam::type>(ref<Type>))> {};
  struct ClosureExpr
      : rule<option(flag<&ast::ClosureExpr::isAsync>(kw<"async">)) +
             option(flag<&ast::ClosureExpr::isMove>(kw<"move">)) +
             (ref<OROR> |
              (lit<"|"> +
               many(append<&ast::ClosureExpr::params>(ref<ClosureParam>),
                    lit<",">, trailing) +
               lit<"|">)) +
             ((ref<RARROW> +
               assign<&ast::ClosureExpr::returnType>(ref<TypeNoBounds>) +
               assign<&ast::ClosureExpr::body>(ref<BlockExpr>))  //
              | assign<&ast::ClosureExpr::body>(ref<Expression>))> {};

  struct PrimaryExpr
      : rule<ref<LiteralExpr>  //
             | ref<BlockLike>  //
             | (some(append<&ast::AttrExpr::attrs>(ref<OuterAttribute>)) +
                !lit<"#"> + assign<&ast::AttrExpr::value>(ref<Expression>))  //
             | ref<ClosureExpr>                                              //
             | ref<StructExpr>                                               //
             | ref<GroupedExpr>                                              //
             | ref<ArrayExpr>                                                //
             | ref<TupleExpr>                                                //
             | (kw<"continue"> + option(assign<&ast::ContinueExpr::label>(
                                     ref<LIFETIME_OR_LABEL>)))  //
             | (kw<"break"> +
                option(assign<&ast::BreakExpr::label>(ref<LIFETIME_OR_LABEL>)) +
                option(assign<&ast::BreakExpr::value>(ref<Expression>)))  //
             | (kw<"return"> +
                option(assign<&ast::ReturnExpr::value>(ref<Expression>)))  //
             | ref<PathExpr>                                               //
             | (ref<SimplePath> + lit<"!"> +
                nest<&ast::MacroExpr::path>(
                    assign<&ast::MacroExpr::tokens>(ref<DelimTokenTree>)))> {};

  // A `(` right behind `.name` opens the arguments of a method call: only the
  // other steps take a call behind them.
  static constexpr auto CallSteps = many(nest<&ast::CallExpr::callee>(
      lit<"("> +
      many(append<&ast::CallExpr::args>(ref<Expression>), lit<",">, trailing) +
      lit<")">));
  struct PostfixExpr
      : rule<ref<PrimaryExpr> + CallSteps +
             many(
                 ((nest<&ast::MethodCallExpr::receiver>(
                       ref<DOT> +
                       assign<&ast::MethodCallExpr::method>(Identifier) +
                       option(ref<PATHSEP> +
                              assign<&ast::MethodCallExpr::genericArgs>(
                                  ref<GenericArgs>)) +
                       lit<"("> +
                       many(append<&ast::MethodCallExpr::args>(ref<Expression>),
                            lit<",">, trailing) +
                       lit<")">)                                              //
                   | nest<&ast::AwaitExpr::receiver>(ref<DOT> + kw<"await">)  //
                   | nest<&ast::TupleIndexExpr::receiver>(
                         ref<DOT> + assign<&ast::TupleIndexExpr::index>(
                                        ref<INTEGER_LIT>))  //
                   | nest<&ast::IndexExpr::receiver>(
                         lit<"["> +
                         assign<&ast::IndexExpr::index>(ref<Expression>) +
                         lit<"]">)  //
                   | nest<&ast::TryExpr::receiver>(ref<QUESTIONMARK>)) +
                  CallSteps)  //
                 |
                 nest<&ast::FieldExpr::receiver>(
                     ref<DOT> + assign<&ast::FieldExpr::field>(Identifier)))> {
  };

  struct UnaryExpr
      : rule<
            (flag<&ast::BorrowExpr::doubleAmp>(ref<ANDAND>) +
             option((flag<&ast::BorrowExpr::isRaw>(kw<"raw">) +
                     (flag<&ast::BorrowExpr::isMut>(kw<"mut">) | kw<"const">)) |
                    flag<&ast::BorrowExpr::isMut>(kw<"mut">)) +
             assign<&ast::BorrowExpr::operand>(ref<UnaryExpr>))  //
            |
            (ref<AND> +
             option((flag<&ast::BorrowExpr::isRaw>(kw<"raw">) +
                     (flag<&ast::BorrowExpr::isMut>(kw<"mut">) | kw<"const">)) |
                    flag<&ast::BorrowExpr::isMut>(kw<"mut">)) +
             assign<&ast::BorrowExpr::operand>(ref<UnaryExpr>))               //
            | (ref<STAR> + assign<&ast::DerefExpr::operand>(ref<UnaryExpr>))  //
            | (assign<&ast::UnaryExpr::op>(lit<"-", !cr<"=>">> |
                                           lit<"!", !cr<"=">>) +
               assign<&ast::UnaryExpr::operand>(ref<UnaryExpr>))  //
            | ref<PostfixExpr>> {};

  struct CastExpr
      : rule<ref<UnaryExpr> +
             many(nest<&ast::CastExpr::operand>(
                 kw<"as"> + assign<&ast::CastExpr::type>(ref<TypeNoBounds>)))> {
  };

  // One table for every binary level from `*` to `||`, the tightest first.
  struct LogicalOrExpr
      : infix<CastExpr, ast::BinaryExpr,
              levels(
                  left(ref<STAR> |
                       as<ast::Operator::divide>(lit<"/", !cr<"=/*">>) |
                       as<ast::Operator::remainder>(lit<"%", !cr<"=">>)),
                  left(as<ast::Operator::add>(lit<"+", !cr<"=">>) | ref<MINUS>),
                  left(ref<ShlOp> | ref<ShrOp>), left(ref<AND>),
                  left(as<ast::Operator::bit_xor>(lit<"^", !cr<"=">>)),
                  left(as<ast::Operator::bit_or>(lit<"|">)),
                  left(as<ast::Operator::eq>(lit<"==">) |
                       as<ast::Operator::ne>(lit<"!=">) | ref<LT> | ref<GT> |
                       as<ast::Operator::le>(lit<"<=">) |
                       as<ast::Operator::ge>(lit<">=">)),
                  left(ref<ANDAND>), left(ref<OROR>))> {};

  struct RangeExpr
      : rule<(flag<&ast::RangeExpr::inclusive>(ref<DOTDOTEQ>) +
              assign<&ast::RangeExpr::end>(ref<LogicalOrExpr>))  //
             | (ref<DOTDOT> +
                option(assign<&ast::RangeExpr::end>(ref<LogicalOrExpr>)))  //
             | (assign<&ast::RangeExpr::start>(ref<LogicalOrExpr>) +
                ((flag<&ast::RangeExpr::inclusive>(ref<DOTDOTEQ>) +
                  assign<&ast::RangeExpr::end>(ref<LogicalOrExpr>))  //
                 | (ref<DOTDOT> + option(assign<&ast::RangeExpr::end>(
                                      ref<LogicalOrExpr>)))))  //
             | ref<LogicalOrExpr>> {};

  struct Expression
      : infix<RangeExpr, ast::BinaryExpr,
              right(ref<EQ> | as<ast::Operator::add_assign>(lit<"+=">) |
                    as<ast::Operator::sub_assign>(lit<"-=">) |
                    as<ast::Operator::mul_assign>(lit<"*=">) |
                    as<ast::Operator::div_assign>(lit<"/=">) |
                    as<ast::Operator::rem_assign>(lit<"%=">) |
                    as<ast::Operator::bitand_assign>(lit<"&=">) |
                    as<ast::Operator::bitor_assign>(lit<"|=">) |
                    as<ast::Operator::bitxor_assign>(lit<"^=">) |
                    as<ast::Operator::shl_assign>(lit<"<<=">) |
                    as<ast::Operator::shr_assign>(lit<">>=">))> {};

  struct BlockExpr
      : rule<lit<"{"> +
             many(append<&ast::BlockExpr::innerAttrs>(ref<InnerAttribute>)) +
             many(append<&ast::BlockExpr::statements>(ref<Statement>) |
                  lit<";">) +
             option(assign<&ast::BlockExpr::tailExpr>(ref<Expression>)) +
             lit<"}">> {};
  struct AsyncBlockExpr
      : rule<kw<"async"> +
             option(flag<&ast::AsyncBlockExpr::isMove>(kw<"move">)) +
             assign<&ast::AsyncBlockExpr::body>(ref<BlockExpr>)> {};
  struct UnsafeBlockExpr
      : rule<kw<"unsafe"> +
             assign<&ast::UnsafeBlockExpr::body>(ref<BlockExpr>)> {};

  struct InfiniteLoopExpr
      : rule<option(
                 assign<&ast::InfiniteLoopExpr::label>(ref<LIFETIME_OR_LABEL>) +
                 lit<":">) +
             kw<"loop"> +
             assign<&ast::InfiniteLoopExpr::body>(ref<BlockExpr>)> {};
  struct WhileLetLoopExpr
      : rule<option(
                 assign<&ast::WhileLetLoopExpr::label>(ref<LIFETIME_OR_LABEL>) +
                 lit<":">) +
             kw<"while"> + kw<"let"> +
             assign<&ast::WhileLetLoopExpr::pattern>(ref<Pattern>) + ref<EQ> +
             assign<&ast::WhileLetLoopExpr::value>(ref<Expression>) +
             assign<&ast::WhileLetLoopExpr::body>(ref<BlockExpr>)> {};
  struct WhileLoopExpr
      : rule<option(assign<&ast::WhileLoopExpr::label>(ref<LIFETIME_OR_LABEL>) +
                    lit<":">) +
             kw<"while"> + assign<&ast::WhileLoopExpr::cond>(ref<Expression>) +
             assign<&ast::WhileLoopExpr::body>(ref<BlockExpr>)> {};
  struct ForLoopExpr
      : rule<option(assign<&ast::ForLoopExpr::label>(ref<LIFETIME_OR_LABEL>) +
                    lit<":">) +
             kw<"for"> + assign<&ast::ForLoopExpr::pattern>(ref<Pattern>) +
             kw<"in"> + assign<&ast::ForLoopExpr::iter>(ref<Expression>) +
             assign<&ast::ForLoopExpr::body>(ref<BlockExpr>)> {};
  struct LoopExprDispatch : rule<ref<WhileLetLoopExpr> | ref<WhileLoopExpr> |
                                 ref<ForLoopExpr> | ref<InfiniteLoopExpr>> {};

  struct IfExpr
      : rule<kw<"if"> + assign<&ast::IfExpr::cond>(ref<Expression>) +
             assign<&ast::IfExpr::thenBranch>(ref<BlockExpr>) +
             option(commit(kw<"else">, assign<&ast::IfExpr::elseBranch>(
                                           ref<BlockExpr> | ref<IfExpr> |
                                           ref<IfLetExpr>)))> {};
  struct IfLetExpr
      : rule<kw<"if"> + kw<"let"> +
             assign<&ast::IfLetExpr::pattern>(ref<Pattern>) + ref<EQ> +
             assign<&ast::IfLetExpr::value>(ref<Expression>) +
             assign<&ast::IfLetExpr::thenBranch>(ref<BlockExpr>) +
             option(commit(kw<"else">, assign<&ast::IfLetExpr::elseBranch>(
                                           ref<BlockExpr> | ref<IfExpr> |
                                           ref<IfLetExpr>)))> {};

  static constexpr auto MatchArmPrefix =
      many(append<&ast::MatchArm::attrs>(ref<OuterAttribute>)) +
      assign<&ast::MatchArm::pattern>(ref<Pattern>) +
      option(kw<"if"> + assign<&ast::MatchArm::guard>(ref<Expression>)) +
      ref<FATARROW>;
  struct MatchArmBody
      : rule<MatchArmPrefix +
             ((assign<&ast::MatchArm::body>(ref<ExpressionWithBlock>) +
               option(lit<",">)) |
              (assign<&ast::MatchArm::body>(ref<Expression>) + lit<",">))> {};
  struct LastMatchArm
      : rule<MatchArmPrefix + assign<&ast::MatchArm::body>(ref<Expression>)> {};
  struct MatchExpr
      : rule<kw<"match"> + assign<&ast::MatchExpr::subject>(ref<Expression>) +
             lit<"{"> +
             many(append<&ast::MatchExpr::innerAttrs>(ref<InnerAttribute>)) +
             many(append<&ast::MatchExpr::arms>(ref<MatchArmBody>)) +
             option(append<&ast::MatchExpr::arms>(ref<LastMatchArm>)) +
             lit<"}">> {};

  // `#[attr] if cond {} ` at statement level needs the block-shaped
  // reading (no mandatory trailing `;`): the general `AttrExpr` in Primary
  // only reaches it through `Expression`, which does require one.
  struct AttrExpressionWithBlock
      : rule<some(append<&ast::AttrExpr::attrs>(ref<OuterAttribute>)) +
             assign<&ast::AttrExpr::value>(ref<BlockLike>)> {};
  struct BlockLike : rule<ref<BlockExpr> | ref<AsyncBlockExpr> |
                          ref<UnsafeBlockExpr> | ref<LoopExprDispatch> |
                          ref<IfLetExpr> | ref<IfExpr> | ref<MatchExpr>> {};
  struct ExpressionWithBlock
      : rule<ref<BlockLike> | ref<AttrExpressionWithBlock>> {};

  // Statements.
  struct LetStatement
      : rule<many(append<&ast::LetStmt::attrs>(ref<OuterAttribute>)) +
             kw<"let"> + assign<&ast::LetStmt::pattern>(ref<PatternNoTopAlt>) +
             option(lit<":"> + assign<&ast::LetStmt::type>(ref<Type>)) +
             option(ref<EQ> + assign<&ast::LetStmt::value>(ref<Expression>) +
                    option(kw<"else"> +
                           assign<&ast::LetStmt::elseBranch>(ref<BlockExpr>))) +
             lit<";">> {};
  // A block ends its statement where the text reads on after it.
  struct ExpressionStatement
      : rule<(assign<&ast::ExprStmt::value>(ref<ExpressionWithBlock>) +
              option(lit<";">)) |
             (assign<&ast::ExprStmt::value>(ref<Expression>) + lit<";">)> {};

  struct Statement
      : rule<ref<Item> | ref<LetStatement> | ref<ExpressionStatement>> {};

  // Items.
  static constexpr auto ItemAttrs =
      many(append<&ast::Item::attrs>(ref<OuterAttribute>));

  // `self::A` is a path, not a receiver with a type.
  static constexpr auto SelfColon = lit<":", !cr<":">>;
  struct SelfParam
      : rule<many(append<&ast::FnParam::attrs>(ref<OuterAttribute>)) +
             ((option(flag<&ast::FnParam::selfByRef>(ref<AND>) +
                      option(assign<&ast::FnParam::selfLifetime>(Lifetime))) +
               option(flag<&ast::FnParam::isMut>(kw<"mut">)) +
               flag<&ast::FnParam::isSelf>(kw<"self">))  //
              | (option(flag<&ast::FnParam::isMut>(kw<"mut">)) +
                 flag<&ast::FnParam::isSelf>(kw<"self">) + SelfColon +
                 assign<&ast::FnParam::selfType>(ref<Type>)))> {};
  // Only the first parameter can be a receiver, even after attributes.
  static constexpr auto Receiver =
      (option(ref<AND> + option(Lifetime)) + option(kw<"mut">) + kw<"self"> +
       (lit<","> | lit<")">)) |
      (option(kw<"mut">) + kw<"self"> + SelfColon + !ref<DOTDOTDOT>);
  struct FunctionParam
      : rule<many(append<&ast::FnParam::attrs>(ref<OuterAttribute>)) +
             !Receiver +
             ((assign<&ast::FnParam::pattern>(ref<Pattern>) + lit<":"> +
               (assign<&ast::FnParam::type>(ref<Type>) |
                flag<&ast::FnParam::variadic>(ref<DOTDOTDOT>)))  //
              | flag<&ast::FnParam::variadic>(ref<DOTDOTDOT>)    //
              | assign<&ast::FnParam::type>(ref<Type>))> {};
  static constexpr auto FunctionParams = some(
      append<&ast::Function::params>(ref<FunctionParam>), lit<",">, trailing);
  struct Function
      : rule<ItemAttrs + option(assign<&ast::Function::vis>(ref<Visibility>)) +
             option(flag<&ast::Function::isConst>(kw<"const">)) +
             option(flag<&ast::Function::isAsync>(kw<"async">)) +
             option(flag<&ast::Function::isUnsafe>(kw<"unsafe">)) +
             option(flag<&ast::Function::isExtern>(kw<"extern">) +
                    option(assign<&ast::Function::abi>(ref<STRING_LIT>))) +
             kw<"fn"> + assign<&ast::Function::name>(Identifier) +
             option(assign<&ast::Function::generics>(ref<GenericParams>)) +
             lit<"("> +
             option((append<&ast::Function::params>(ref<SelfParam>) +
                     option(lit<","> + option(FunctionParams)))  //
                    | FunctionParams) +
             lit<")"> +
             option(ref<RARROW> +
                    assign<&ast::Function::returnType>(ref<Type>)) +
             option(assign<&ast::Function::whereClause>(ref<WhereClause>)) +
             (assign<&ast::Function::body>(ref<BlockExpr>) | lit<";">)> {};

  struct TypeAlias
      : rule<ItemAttrs + option(assign<&ast::TypeAlias::vis>(ref<Visibility>)) +
             kw<"type"> + assign<&ast::TypeAlias::name>(Identifier) +
             option(assign<&ast::TypeAlias::generics>(ref<GenericParams>)) +
             option(assign<&ast::TypeAlias::whereClause>(ref<WhereClause>)) +
             option(ref<EQ> + assign<&ast::TypeAlias::type>(ref<Type>)) +
             lit<";">> {};

  struct StructField
      : rule<many(append<&ast::StructField::attrs>(ref<OuterAttribute>)) +
             option(assign<&ast::StructField::vis>(ref<Visibility>)) +
             assign<&ast::StructField::name>(Identifier) + lit<":"> +
             assign<&ast::StructField::type>(ref<Type>)> {};
  struct TupleField
      : rule<many(append<&ast::TupleField::attrs>(ref<OuterAttribute>)) +
             option(assign<&ast::TupleField::vis>(ref<Visibility>)) +
             assign<&ast::TupleField::type>(ref<Type>)> {};
  struct Struct
      : rule<(ItemAttrs + option(assign<&ast::Struct::vis>(ref<Visibility>)) +
              kw<"struct"> + assign<&ast::Struct::name>(Identifier) +
              option(assign<&ast::Struct::generics>(ref<GenericParams>)) +
              option(assign<&ast::Struct::whereClause>(ref<WhereClause>)) +
              ((lit<"{"> +
                many(append<&ast::Struct::fields>(ref<StructField>), lit<",">,
                     trailing) +
                lit<"}">)    //
               | lit<";">))  //
             | (ItemAttrs + option(assign<&ast::Struct::vis>(ref<Visibility>)) +
                kw<"struct"> + assign<&ast::Struct::name>(Identifier) +
                option(assign<&ast::Struct::generics>(ref<GenericParams>)) +
                flag<&ast::Struct::isTuple>(lit<"(">) +
                many(append<&ast::Struct::tupleFields>(ref<TupleField>),
                     lit<",">, trailing) +
                lit<")"> +
                option(assign<&ast::Struct::whereClause>(ref<WhereClause>)) +
                lit<";">)> {};

  struct EnumVariant
      : rule<many(append<&ast::EnumVariant::attrs>(ref<OuterAttribute>)) +
             option(assign<&ast::EnumVariant::vis>(ref<Visibility>)) +
             assign<&ast::EnumVariant::name>(Identifier) +
             option(
                 (flag<&ast::EnumVariant::isTuple>(lit<"(">) +
                  many(append<&ast::EnumVariant::tupleFields>(ref<TupleField>),
                       lit<",">, trailing) +
                  lit<")">)  //
                 | (flag<&ast::EnumVariant::isStruct>(lit<"{">) +
                    many(append<&ast::EnumVariant::structFields>(
                             ref<StructField>),
                         lit<",">, trailing) +
                    lit<"}">)  //
                 | (ref<EQ> + assign<&ast::EnumVariant::discriminant>(
                                  ref<Expression>)))> {};
  struct Enum
      : rule<ItemAttrs + option(assign<&ast::Enum::vis>(ref<Visibility>)) +
             kw<"enum"> + assign<&ast::Enum::name>(Identifier) +
             option(assign<&ast::Enum::generics>(ref<GenericParams>)) +
             option(assign<&ast::Enum::whereClause>(ref<WhereClause>)) +
             lit<"{"> +
             many(append<&ast::Enum::variants>(ref<EnumVariant>), lit<",">,
                  trailing) +
             lit<"}">> {};

  struct Union
      : rule<ItemAttrs + option(assign<&ast::Union::vis>(ref<Visibility>)) +
             kw<"union"> + assign<&ast::Union::name>(Identifier) +
             option(assign<&ast::Union::generics>(ref<GenericParams>)) +
             option(assign<&ast::Union::whereClause>(ref<WhereClause>)) +
             lit<"{"> +
             some(append<&ast::Union::fields>(ref<StructField>), lit<",">,
                  trailing) +
             lit<"}">> {};

  struct ConstItem
      : rule<ItemAttrs + option(assign<&ast::ConstItem::vis>(ref<Visibility>)) +
             kw<"const"> +
             (assign<&ast::ConstItem::name>(Identifier) |
              ref<UNDERSCORE>)+lit<":"> +
             assign<&ast::ConstItem::type>(ref<Type>) +
             option(ref<EQ> + assign<&ast::ConstItem::value>(ref<Expression>)) +
             lit<";">> {};
  struct StaticItem
      : rule<
            ItemAttrs + option(assign<&ast::StaticItem::vis>(ref<Visibility>)) +
            kw<"static"> + option(flag<&ast::StaticItem::isMut>(kw<"mut">)) +
            assign<&ast::StaticItem::name>(Identifier) + lit<":"> +
            assign<&ast::StaticItem::type>(ref<Type>) +
            option(ref<EQ> + assign<&ast::StaticItem::value>(ref<Expression>)) +
            lit<";">> {};

  template <auto Member>
  static constexpr auto MacroItemTokens =
      (assign<Member>(ref<BraceTokenTree>) + option(lit<";">)) |
      (assign<Member>(ref<GroupTokenTree>) + lit<";">);
  // Without attributes it starts as a MacroExpr does: what follows its tokens
  // tells the two apart. A `m!{}` that ends a block is an item.
  struct MacroItem
      : rule<(ref<SimplePath> + lit<"!"> +
              nest<&ast::MacroStmt::path>(
                  assign<&ast::MacroStmt::tokens>(ref<BraceTokenTree>) +
                  option(lit<";">))) |
             (ref<SimplePath> + lit<"!"> +
              nest<&ast::MacroStmt::path>(
                  assign<&ast::MacroStmt::tokens>(ref<GroupTokenTree>) +
                  lit<";">)) |
             (some(append<&ast::Item::attrs>(ref<OuterAttribute>)) +
              assign<&ast::MacroStmt::path>(ref<SimplePath>) + lit<"!"> +
              MacroItemTokens<&ast::MacroStmt::tokens>)> {};

  static constexpr auto AssociatedItem =
      ref<TypeAlias> | ref<ConstItem> | ref<Function> | ref<MacroItem>;

  struct TraitRule
      : rule<ItemAttrs + option(assign<&ast::Trait::vis>(ref<Visibility>)) +
             option(flag<&ast::Trait::isUnsafe>(kw<"unsafe">)) + kw<"trait"> +
             assign<&ast::Trait::name>(Identifier) +
             option(assign<&ast::Trait::generics>(ref<GenericParams>)) +
             option(lit<":"> +
                    many(append<&ast::Trait::supertraits>(TraitBoundOrLifetime),
                         lit<"+">, trailing)) +
             option(assign<&ast::Trait::whereClause>(ref<WhereClause>)) +
             lit<"{"> +
             many(append<&ast::Trait::innerAttrs>(ref<InnerAttribute>)) +
             many(append<&ast::Trait::items>(AssociatedItem)) + lit<"}">> {};

  struct Impl
      : rule<ItemAttrs + option(flag<&ast::Impl::isUnsafe>(kw<"unsafe">)) +
             kw<"impl"> +
             option(assign<&ast::Impl::generics>(ref<GenericParams>)) +
             ((option(flag<&ast::Impl::isNegative>(lit<"!">)) +
               assign<&ast::Impl::traitRef>(ref<TypePath>) + kw<"for"> +
               assign<&ast::Impl::type>(ref<Type>))  //
              | assign<&ast::Impl::type>(ref<Type>)) +
             option(assign<&ast::Impl::whereClause>(ref<WhereClause>)) +
             lit<"{"> +
             many(append<&ast::Impl::innerAttrs>(ref<InnerAttribute>)) +
             many(append<&ast::Impl::items>(AssociatedItem)) + lit<"}">> {};

  struct ExternBlock
      : rule<ItemAttrs +
             option(assign<&ast::ExternBlock::vis>(ref<Visibility>)) +
             option(flag<&ast::ExternBlock::isUnsafe>(kw<"unsafe">)) +
             kw<"extern"> +
             option(assign<&ast::ExternBlock::abi>(ref<STRING_LIT>)) +
             lit<"{"> +
             many(append<&ast::ExternBlock::innerAttrs>(ref<InnerAttribute>)) +
             many(append<&ast::ExternBlock::items>(
                 ref<StaticItem> | ref<Function> | ref<MacroItem>)) +
             lit<"}">> {};

  struct ModuleItem
      : rule<ItemAttrs + option(assign<&ast::Module::vis>(ref<Visibility>)) +
             option(flag<&ast::Module::isUnsafe>(kw<"unsafe">)) + kw<"mod"> +
             assign<&ast::Module::name>(Identifier) +
             (lit<";">  //
              | (flag<&ast::Module::isInline>(lit<"{">) +
                 many(append<&ast::Module::innerAttrs>(ref<InnerAttribute>)) +
                 many(append<&ast::Module::items>(ref<Item>)) + lit<"}">))> {};

  struct ExternCrate
      : rule<ItemAttrs +
             option(assign<&ast::ExternCrate::vis>(ref<Visibility>)) +
             kw<"extern"> + kw<"crate"> +
             assign<&ast::ExternCrate::name>(Identifier | kw<"self">) +
             option(kw<"as"> + assign<&ast::ExternCrate::asName>(
                                   Identifier | ref<UNDERSCORE>)) +
             lit<";">> {};

  struct UseTree;
  static constexpr auto UseGroup =
      flag<&ast::UseTree::isGlob>(ref<STAR>) |
      (lit<"{"> +
       many(append<&ast::UseTree::nested>(ref<UseTree>), lit<",">, trailing) +
       lit<"}">);
  struct UseTree
      : rule<(assign<&ast::UseTree::path>(ref<SimplePath>) +
              ((ref<PATHSEP> + UseGroup) |
               option(kw<"as"> + assign<&ast::UseTree::asName>(
                                     Identifier | ref<UNDERSCORE>)))) |
             (option(flag<&ast::UseTree::leadingSep>(ref<PATHSEP>)) +
              UseGroup)> {};
  struct UseDecl
      : rule<ItemAttrs + option(assign<&ast::UseDecl::vis>(ref<Visibility>)) +
             kw<"use"> + assign<&ast::UseDecl::tree>(ref<UseTree>) + lit<";">> {
  };

  struct MacroRulesDef : rule<ItemAttrs + kw<"macro_rules"> + lit<"!"> +
                              assign<&ast::MacroRulesDef::name>(Identifier) +
                              MacroItemTokens<&ast::MacroRulesDef::tokens>> {};

  struct Item
      : rule<ref<ModuleItem> | ref<ExternCrate> | ref<UseDecl> | ref<Function> |
             ref<TypeAlias> | ref<Struct> | ref<Enum> | ref<Union> |
             ref<ConstItem> | ref<StaticItem> | ref<TraitRule> | ref<Impl> |
             ref<ExternBlock> | ref<MacroRulesDef> | ref<MacroItem>> {};

  struct Crate
      : rule<option(lit<"\xEF\xBB\xBF">) + option(ref<SHEBANG>) +
             many(append<&ast::Crate::innerAttrs>(ref<InnerAttribute>)) +
             many(append<&ast::Crate::items>(ref<Item>))> {};

  using entry = Crate;
  using ignored = WS;
  using hidden =
      list<LINE_COMMENT, BLOCK_COMMENT, INNER_LINE_DOC, OUTER_LINE_DOC>;
  static constexpr auto word_boundary = uc::XID_Continue;
};

}  // namespace rust
