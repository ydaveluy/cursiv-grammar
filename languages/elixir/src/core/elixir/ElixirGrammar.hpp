#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "elixir/ast.hpp"

namespace elixir {

inline constexpr auto dropFirst = [](std::string_view t) {
  return t.substr(1);
};
template <cursiv::str Close>
inline constexpr auto heredoc_tail = [](std::string_view text) {
  using Result = cursiv::ConversionResult<std::string_view>;
  const std::string_view close{Close.data, Close.size()};
  if (text.size() < close.size() || !text.ends_with(close))
    return Result::err("Incomplete heredoc closing line");
  const auto body = text.substr(0, text.size() - close.size());
  const auto newline = body.rfind('\n');
  if (newline == body.npos ||
      body.substr(newline + 1).find_first_not_of(" \t") != body.npos)
    return Result::err(
        "A heredoc closing delimiter must begin an indented line");
  return Result::ok(body);
};

struct Elixir : cursiv::GrammarSpec {
  struct COMMENT : terminal<lit<"#"> + many(cr<R"(^\r\n)">)> {};
  struct INTERP_OPEN : terminal<lit<"#{"> + many(s | ref<COMMENT>)> {};
  static constexpr auto word_boundary =
      cr<"a-zA-Z0-9_?!"> | uc::L | uc::Nl | uc::Mn | uc::Mc | uc::Nd | uc::Pc;

  // A line that starts with one of these goes on with the line before. `+`,
  // `-`, `&`, `^`, `!`, `<<` and `...` start an expression.
  static constexpr auto LineContinuation =
      lit<"|"> | lit<"="> | lit<">"> | lit<"*"> | lit<"/"> | lit<"<<<"> |
      lit<"<<~"> | (lit<"<"> + !lit<"<">) | lit<"++"> | lit<"--"> | lit<"->"> |
      lit<"&&"> | lit<"^^^"> | lit<"!="> | lit<"~>"> | lit<"::"> | lit<"\\\\"> |
      (lit<"."> + !lit<"..">) |
      ((lit<"when"> | lit<"and"> | lit<"or"> | lit<"in"> | lit<"do"> |
        lit<"not in">)+!(word_boundary | lit<":">));
  static constexpr auto LineBreaks =
      some((lit<"\r\n"> | lit<"\n"> | lit<"\r">)+many(cr<" \t">));
  // The line breaks before a comment are blanks: the ones after it decide.
  struct NL : terminal<LineBreaks + !(cr<R"( \t\r\n#)"> | LineContinuation)> {};
  struct SPACES
      : terminal<some(cr<R"( \t)"> | (lit<"\\"> + (lit<"\r\n"> | lit<"\n">))) |
                 (LineBreaks + &(lit<"#"> | LineContinuation))> {};

  struct TRUE : terminal<kw<"true">> {};
  struct FALSE : terminal<kw<"false">> {};
  struct NIL : terminal<kw<"nil">> {};
  struct WHEN : terminal<kw<"when">> {};
  struct AND : terminal<kw<"and">> {};
  struct OR : terminal<kw<"or">> {};
  struct NOT : terminal<kw<"not">> {};
  struct IN : terminal<kw<"in">> {};
  struct FN : terminal<kw<"fn">> {};
  struct DO : terminal<kw<"do">> {};
  struct END : terminal<kw<"end">> {};
  struct CATCH : terminal<kw<"catch">> {};
  struct RESCUE : terminal<kw<"rescue">> {};
  struct AFTER : terminal<kw<"after">> {};
  struct ELSE : terminal<kw<"else">> {};
  static constexpr auto EscapeSeq = lit<"\\"> + any;

  static constexpr auto AtomOperatorTok =
      lit<"<<>>"> | lit<"%{}"> | lit<"%"> | lit<"{}"> | lit<"..//"> |
      lit<"~~~"> | lit<"**"> | lit<"^^^"> | lit<"..."> | lit<"@"> | lit<"."> |
      lit<"!"> | lit<"^"> | lit<"---"> | lit<"*"> | lit<"/"> | lit<"+"> |
      lit<"-"> | lit<"++"> | lit<"--"> | lit<"+++"> | lit<".."> | lit<"<>"> |
      lit<"|>"> | lit<"<<<"> | lit<">>>"> | lit<"<<~"> | lit<"~>>"> |
      lit<"<~"> | lit<"~>"> | lit<"<~>"> | lit<"<|>"> | lit<"<"> | lit<">"> |
      lit<"<="> | lit<">="> | lit<"=="> | lit<"!="> | lit<"=~"> | lit<"==="> |
      lit<"!=="> | lit<"&&"> | lit<"&&&"> | lit<"||"> | lit<"|||"> | lit<"="> |
      lit<"&"> | lit<"|"> | lit<"::"> | lit<"<-"> | lit<"->"> | lit<"\\\\">;

  struct ATOM : terminal<as<dropFirst>(
                    lit<":"> +
                    (((uc::L | cr<"_">)+many(uc::L | uc::Nl | uc::Mn | uc::Mc |
                                             uc::Nd | uc::Pc | cr<"_0-9@">) +
                      option(cr<"!?">)) |
                     AtomOperatorTok))> {};

  struct CODEPOINT : terminal<as<dropFirst>(
                         lit<"?"> + ((lit<"\\"> + any) | (!lit<"\\"> + any)))> {
  };

  struct HEXADECIMAL : terminal<lit<"0x"> + some(cr<"0-9a-fA-F">) +
                                many(lit<"_"> + some(cr<"0-9a-fA-F">))> {};
  struct OCTAL : terminal<lit<"0o"> + some(cr<"0-7">) +
                          many(lit<"_"> + some(cr<"0-7">))> {};
  struct BINARY
      : terminal<lit<"0b"> + some(cr<"01">) + many(lit<"_"> + some(cr<"01">))> {
  };
  struct INTEGER : terminal<some(d) + many(lit<"_"> + some(d))> {};
  static constexpr auto DecimalDigits = some(d) + many(lit<"_"> + some(d));
  struct FLOAT : terminal<DecimalDigits + lit<"."> + DecimalDigits +
                          option(cr<"eE"> + option(cr<"+-">) + DecimalDigits)> {
  };

  struct ALIAS : terminal<cr<"A-Z"> + many(uc::L | uc::Nl | uc::Mn | uc::Mc |
                                           uc::Nd | uc::Pc | cr<"_0-9">)> {};
  struct VARIABLE : terminal<(uc::Ll | uc::Lm | uc::Lo | uc::Nl |
                              cr<"_">)+many(uc::L | uc::Nl | uc::Mn | uc::Mc |
                                            uc::Nd | uc::Pc | cr<"_0-9">) +
                             option(cr<"!?">)> {};

  // The key of an option and its colon are one token, as in `do: x`.
  struct KEY
      : terminal<as<[](std::string_view text) {
        return text.substr(0, text.size() - 1);
      }>((AtomOperatorTok |
          ((uc::L | uc::Nl | cr<"_">)+many(uc::L | uc::Nl | uc::Mn | uc::Mc |
                                           uc::Nd | uc::Pc | cr<"_0-9@">) +
           option(cr<"!?">))) +
         lit<":", &cr<" \t\r\n">>)> {};

  static constexpr auto NLs = many(ref<NL>);
  static constexpr auto Comma = lit<","> + NLs;
  static constexpr auto Eoe = some(lit<";"> | ref<NL>);

  // `WithBlock` is false in the arguments of a call without parentheses: a
  // `do` that follows them belongs to that call.
  template <bool WithBlock>
  struct Expr;
  using Expression = Expr<true>;
  using NoDoExpression = Expr<false>;
  struct Block;
  struct ClauseBlock;
  struct Section;
  struct ClauseBody;
  template <bool WithBlock>
  struct AmpWrapExpr;
  template <bool WithBlock>
  struct TypeExpr;
  template <bool WithBlock>
  struct WhenExpr;
  template <bool WithBlock>
  struct UnaryOpExpr;
  struct PostfixExpr;
  struct NamedPrimary;
  struct AtExpr;
  static constexpr auto Reserved =
      ref<TRUE> | ref<FALSE> | ref<NIL> | ref<WHEN> | ref<AND> | ref<OR> |
      ref<NOT> | ref<IN> | ref<FN> | ref<DO> | ref<END> | ref<CATCH> |
      ref<RESCUE> | ref<AFTER> | ref<ELSE>;
  struct VariableName : rule<as<[](std::string_view s) { return s; }>(
                            !Reserved + ref<VARIABLE>)> {};
  static constexpr auto KeywordNameTok = ref<VARIABLE> | Reserved;
  struct VarRef : rule<assign<&ast::VarRef::name>(ref<VariableName>)> {};
  static constexpr auto AnyOperatorTok =
      lit<"**"> | lit<"^^^"> | lit<"..."> | lit<"+"> | lit<"-"> | lit<"!"> |
      lit<"^"> | ref<NOT> | lit<"~~~"> | lit<"*"> | lit<"/"> | lit<"++"> |
      lit<"--"> | lit<"+++"> | lit<"---"> | lit<".."> | lit<"<>"> | ref<IN> |
      lit<"<"> | lit<">"> | lit<"<="> | lit<">="> | lit<"=="> | lit<"!="> |
      lit<"=~"> | lit<"==="> | lit<"!=="> | lit<"&&"> | lit<"&&&"> | ref<AND> |
      lit<"||"> | lit<"|||"> | ref<OR> | lit<"<<<"> | lit<">>>"> | lit<"<<~"> |
      lit<"~>>"> | lit<"<~"> | lit<"~>"> | lit<"<~>"> | lit<"<|>"> | lit<"|>"> |
      lit<"@"> | lit<"="> | lit<"|"> | lit<"::"> | lit<"<-"> | lit<"\\\\"> |
      lit<"&"> | ref<WHEN>;
  struct OperatorLit : rule<assign<&ast::OperatorLit::text>(AnyOperatorTok)> {};

  struct Bool : rule<create<ast::BoolLit> +
                     (flag<&ast::BoolLit::value>(ref<TRUE>) | ref<FALSE>)> {};
  struct Nil : rule<create<ast::NilLit> + ref<NIL>> {};
  struct Alias : rule<assign<&ast::AliasLit::name>(ref<ALIAS>)> {};

  struct IntegerLit : rule<assign<&ast::IntegerLit::text>(ref<INTEGER>)> {};
  struct HexLit : rule<assign<&ast::HexLit::text>(ref<HEXADECIMAL>)> {};
  struct OctalLit : rule<assign<&ast::OctalLit::text>(ref<OCTAL>)> {};
  struct BinLit : rule<assign<&ast::BinLit::text>(ref<BINARY>)> {};
  struct FloatLit : rule<assign<&ast::FloatLit::text>(ref<FLOAT>)> {};

  struct CAPTURE_INDEX : terminal<lit<"&", &d>> {};
  struct CAPTURE_OP : terminal<lit<"&", !d>> {};
  struct CaptureInt
      : rule<create<ast::AmpExpr>(
            ref<CAPTURE_INDEX> +
            assign<&ast::AmpExpr::operand>(ref<IntegerLit> | ref<HexLit> |
                                           ref<OctalLit> | ref<BinLit>))> {};

  // The string is raw; only an interpolation restores normal trivia.
  template <auto Texts, auto Holes, class Fragment, cursiv::str Delimiter>
  static constexpr auto LiteralBody =
      tight(skip(ignore<SPACES>, hide<COMMENT>, lit<Delimiter>) +
            append<Texts>(ref<Fragment>) +
            many(ref<INTERP_OPEN> +
                 skip(ignore<SPACES>, hide<COMMENT>,
                      append<Holes>(ref<Block>) + lit<"}">) +
                 append<Texts>(ref<Fragment>)) +
            lit<Delimiter>);
  struct StrText : terminal<some((lit<"\\"> + any) | lit<"#", !lit<"{">> |
                                 cr<R"(^"\\#)">)> {};
  struct StrFragment : rule<option(ref<StrText>)> {};
  struct StringLit
      : rule<create<ast::StringLit>(
            LiteralBody<&ast::StringLit::texts, &ast::StringLit::holes,
                        StrFragment, "\"">)> {};
  // A triple delimiter closes only after LF/CRLF and horizontal indentation.
  // Keep that closing line's whitespace in the last raw text segment.
  template <cursiv::str Close>
  static constexpr auto heredoc_end =
      (lit<"\r\n"> | lit<"\n">)+many(cr<" \t">) + lit<Close>;
  template <cursiv::str Close>
  struct HeredocEnd : terminal<heredoc_end<Close>> {};
  static constexpr auto heredoc_newline = lit<"\r\n"> | lit<"\n">;
  static constexpr auto heredoc_inline_character =
      cr<R"(^\r\n)"> | lit<"\r", !lit<"\n">>;
  struct HeredocLineStart : terminal<heredoc_newline + many(cr<" \t">)> {};
  template <bool Interpolate>
  static constexpr auto heredoc_character = [] {
    if constexpr (Interpolate)
      return lit<"#", !lit<"{">> | cr<R"(^\\#\r\n)"> | lit<"\r", !lit<"\n">>;
    else
      return cr<R"(^\\\r\n)"> | lit<"\r", !lit<"\n">>;
  }();
  template <bool Interpolate>
  struct HeredocInlineText
      : terminal<some((lit<"\\"> + option(heredoc_inline_character)) |
                      heredoc_character<Interpolate>)> {};
  // At a closing line End is longer than LineStart and wins before the data
  // rule can take its newline. Inline text has no LF/CRLF, so cannot eat it.
  template <bool Interpolate>
  struct HeredocText : rule<some(ref<HeredocInlineText<Interpolate>> |
                                 ref<HeredocLineStart>)> {};
  template <bool Interpolate>
  struct HeredocFragment : rule<option(ref<HeredocText<Interpolate>>)> {};
  template <cursiv::str Close, bool Interpolate>
  struct HeredocLast
      : rule<as<heredoc_tail<Close>>(option(ref<HeredocText<Interpolate>>) +
                                     ref<HeredocEnd<Close>>)> {};
  template <auto Texts, auto Holes, cursiv::str Close, bool Interpolate>
  static constexpr auto heredoc_payload = [] {
    if constexpr (Interpolate)
      return many(append<Texts>(ref<HeredocFragment<true>>) + ref<INTERP_OPEN> +
                  skip(ignore<SPACES>, hide<COMMENT>,
                       append<Holes>(ref<Block>) + lit<"}">)) +
             append<Texts>(ref<HeredocLast<Close, true>>);
    else
      return append<Texts>(ref<HeredocLast<Close, false>>);
  }();
  template <auto Texts, auto Holes, cursiv::str Close>
  static constexpr auto heredoc_literal =
      tight(skip(ignore<SPACES>, hide<COMMENT>, lit<Close>) +
            heredoc_payload<Texts, Holes, Close, true>);
  struct MultiStringLit
      : rule<create<ast::MultiStringLit>(
            heredoc_literal<&ast::MultiStringLit::texts,
                            &ast::MultiStringLit::holes, "\"\"\"">)> {};
  struct CharsText : terminal<some((lit<"\\"> + any) | lit<"#", !lit<"{">> |
                                   cr<R"(^'\\#)">)> {};
  struct CharsFragment : rule<option(ref<CharsText>)> {};
  struct CharlistLit
      : rule<create<ast::CharlistLit>(
            LiteralBody<&ast::CharlistLit::texts, &ast::CharlistLit::holes,
                        CharsFragment, "'">)> {};
  struct MultiCharlistLit
      : rule<create<ast::MultiCharlistLit>(
            heredoc_literal<&ast::MultiCharlistLit::texts,
                            &ast::MultiCharlistLit::holes, "'''">)> {};
  struct QuotedAtom
      : rule<create<ast::QuotedAtomLit>(
            lit<":"> +
            tight((LiteralBody<&ast::QuotedAtomLit::texts,
                               &ast::QuotedAtomLit::holes, StrFragment, "\""> |
                   LiteralBody<&ast::QuotedAtomLit::texts,
                               &ast::QuotedAtomLit::holes, CharsFragment,
                               "'">)))> {};
  struct AtomLit : rule<assign<&ast::AtomLit::text>(ref<ATOM>)> {};
  struct CodepointLit : rule<assign<&ast::CodepointLit::text>(ref<CODEPOINT>)> {
  };
  template <cursiv::str Close>
  struct SigilText : terminal<some((lit<"\\"> + any) | lit<"#", !lit<"{">> |
                                   ~(cr<Close> | cr<R"(\\#)">))> {};
  template <cursiv::str Close>
  struct SigilFragment : rule<option(ref<SigilText<Close>>)> {};
  template <cursiv::str Close>
  struct RawSigilText
      : terminal<some((lit<"\\"> + any) | ~(cr<Close> | cr<R"(\\)">))> {};
  template <cursiv::str Close>
  struct RawSigilFragment : rule<option(ref<RawSigilText<Close>>)> {};
  struct SIGIL_MODIFIERS : terminal<some(cr<"a-zA-Z0-9">)> {};
  template <cursiv::str Open, cursiv::str Close>
  static constexpr auto SigilBody = [] {
    if constexpr (Close.size() == 3)
      return assign<&ast::SigilLit::delimiter>(lit<Open>) +
             heredoc_payload<&ast::SigilLit::texts, &ast::SigilLit::holes,
                             Close, true>;
    else
      return assign<&ast::SigilLit::delimiter>(lit<Open>) +
             append<&ast::SigilLit::texts>(ref<SigilFragment<Close>>) +
             many(ref<INTERP_OPEN> +
                  skip(ignore<SPACES>, hide<COMMENT>,
                       append<&ast::SigilLit::holes>(ref<Block>) + lit<"}">) +
                  append<&ast::SigilLit::texts>(ref<SigilFragment<Close>>)) +
             lit<Close>;
  }();
  template <cursiv::str Open, cursiv::str Close>
  static constexpr auto RawSigilBody = [] {
    if constexpr (Close.size() == 3)
      return assign<&ast::SigilLit::delimiter>(lit<Open>) +
             heredoc_payload<&ast::SigilLit::texts, &ast::SigilLit::holes,
                             Close, false>;
    else
      return assign<&ast::SigilLit::delimiter>(lit<Open>) +
             append<&ast::SigilLit::texts>(ref<RawSigilFragment<Close>>) +
             lit<Close>;
  }();
  struct SigilNameLower : terminal<cr<"a-z">> {};
  struct SigilNameUpper : terminal<cr<"A-Z"> + many(cr<"A-Z0-9">)> {};
  struct SigilLit
      : rule<create<ast::SigilLit>(
            tight(lit<"~"> +
                  ((assign<&ast::SigilLit::name>(ref<SigilNameLower>) +
                    (SigilBody<"/", "/"> | SigilBody<"|", "|"> |
                     SigilBody<"(", ")"> | SigilBody<"[", "]"> |
                     SigilBody<"{", "}"> | SigilBody<"<", ">"> |
                     SigilBody<"\"", "\""> | SigilBody<"'", "'"> |
                     SigilBody<"\"\"\"", "\"\"\""> | SigilBody<"'''", "'''">)) |
                   (assign<&ast::SigilLit::name>(ref<SigilNameUpper>) +
                    (RawSigilBody<"/", "/"> | RawSigilBody<"|", "|"> |
                     RawSigilBody<"(", ")"> | RawSigilBody<"[", "]"> |
                     RawSigilBody<"{", "}"> | RawSigilBody<"<", ">"> |
                     RawSigilBody<"\"", "\""> | RawSigilBody<"'", "'"> |
                     RawSigilBody<"\"\"\"", "\"\"\""> |
                     RawSigilBody<"'''", "'''">)))) +
            option(gap::none +
                   assign<&ast::SigilLit::modifiers>(ref<SIGIL_MODIFIERS>)))> {
  };

  struct NullaryOperator
      : rule<assign<&ast::OperatorLit::text>(lit<"..."> | lit<"..">)> {};
  struct QuotedKey
      : rule<create<ast::QuotedAtomLit>(
            LiteralBody<&ast::QuotedAtomLit::texts, &ast::QuotedAtomLit::holes,
                        StrFragment, "\""> |
            LiteralBody<&ast::QuotedAtomLit::texts, &ast::QuotedAtomLit::holes,
                        CharsFragment, "'">)> {};
  template <class Value>
  struct KeywordOption
      : rule<create<ast::OptionEntry>(
            (assign<&ast::OptionEntry::key>(ref<KEY>) |
             (assign<&ast::OptionEntry::quotedKey>(ref<QuotedKey>) + gap::none +
              lit<":">)) +
            NLs + assign<&ast::OptionEntry::value>(ref<Value>))> {};
  using KeywordOptionRule = KeywordOption<Expression>;
  using NoDoKeywordOptionRule = KeywordOption<NoDoExpression>;
  static constexpr auto ListItem =
      append<&ast::ListExpr::keywords>(ref<KeywordOptionRule>) |
      append<&ast::ListExpr::items>(ref<Expression>);
  struct List
      : rule<create<ast::ListExpr>(
            lit<"["> + NLs +
            option(some(ListItem, Comma) + option(Comma) + NLs) + lit<"]">)> {};
  static constexpr auto TupleItem =
      append<&ast::TupleExpr::keywords>(ref<KeywordOptionRule>) |
      append<&ast::TupleExpr::items>(ref<Expression>);
  struct Tuple
      : rule<create<ast::TupleExpr>(
            lit<"{"> + NLs +
            option(some(TupleItem, Comma) + option(Comma) + NLs) + lit<"}">)> {
  };
  struct MapEntry
      : rule<assign<&ast::MapEntry::key>(ref<Expression>) + lit<"=>"> + NLs +
             assign<&ast::MapEntry::value>(ref<Expression>)> {};
  static constexpr auto MapItem =
      append<&ast::MapExpr::keywords>(ref<KeywordOptionRule>) |
      append<&ast::MapExpr::entries>(ref<MapEntry>) |
      append<&ast::MapExpr::items>(ref<UnaryOpExpr<true>>);
  struct Map
      : rule<create<ast::MapExpr>(
            lit<"%"> +
            option(!lit<"{"> +
                   assign<&ast::MapExpr::structType>(ref<UnaryOpExpr<false>>)) +
            lit<"{"> + NLs +
            option(assign<&ast::MapExpr::base>(ref<AmpWrapExpr<true>>) +
                   lit<"|"> + NLs) +
            option(some(MapItem, Comma) + option(lit<",">) + NLs) + lit<"}">)> {
  };
  struct Bitstring
      : rule<create<ast::BitstringExpr>(
            lit<"<<"> + NLs +
            option(some(append<&ast::BitstringExpr::items>(ref<Expression>),
                        Comma) +
                   option(Comma) + NLs) +
            lit<">>">)> {};
  struct IndexArg
      : rule<create<ast::ListExpr>(
            some(append<&ast::ListExpr::keywords>(ref<KeywordOptionRule>),
                 Comma) +
            option(Comma))> {};
  struct NestedExpr : rule<lit<"("> + NLs +
                           assign<&ast::NestedExpr::inner>(ref<Expression> |
                                                           ref<ClauseBlock>) +
                           NLs + lit<")">> {};
  struct DoBlock
      : rule<create<ast::DoBlock>(
            ref<DO> + assign<&ast::DoBlock::body>(ref<ClauseBlock>) +
            many(append<&ast::DoBlock::sections>(ref<Section>)) + ref<END>)> {};
  struct Section : rule<create<ast::BlockSection>(
                       assign<&ast::BlockSection::kind>(
                           ref<AFTER> | ref<RESCUE> | ref<CATCH> | ref<ELSE>) +
                       assign<&ast::BlockSection::body>(ref<ClauseBlock>))> {};
  template <class T>
  static constexpr auto Params =
      some(append<&T::params>(ref<TypeExpr<true>>), Comma);
  // `->` takes all the line ends after it: the next line is its body.
  template <class T>
  struct Clause
      : rule<create<T>(
            ((lit<"("> + NLs + option(Params<T> + NLs) + lit<")">) |
             option(Params<T>)) +
            option(ref<WHEN> + NLs + assign<&T::guard>(ref<WhenExpr<true>>)) +
            lit<"->"> + NLs + !ref<NL> + assign<&T::body>(ref<ClauseBody>))> {};
  struct ClauseBody : rule<create<ast::Block>(option(
                          some(append<&ast::Block::body>(ref<Expression>) +
                                   !(lit<"->"> | lit<",">),
                               Eoe)))> {};
  static constexpr auto ExpressionBlock =
      option(Eoe) +
      option(some(append<&ast::Block::body>(ref<Expression>), Eoe) +
             option(Eoe));
  struct Block : rule<create<ast::Block>(ExpressionBlock)> {};
  struct ClauseBlock
      : rule<ref<Block> |
             create<ast::Block>(
                 option(Eoe) +
                 some(append<&ast::Block::body>(ref<Clause<ast::ClauseExpr>>),
                      Eoe) +
                 option(Eoe))> {};
  struct AnonFn
      : rule<ref<FN> + NLs +
             some(append<&ast::AnonFn::clauses>(ref<Clause<ast::AnonFnClause>>),
                  Eoe) +
             option(Eoe) + ref<END>> {};
  static constexpr auto DotNameTok = KeywordNameTok;
  struct DotName : rule<assign<&ast::VarRef::name>(DotNameTok)> {};
  struct DotMember : rule<ref<DotName> | ref<Alias> | ref<OperatorLit> |
                          ref<AtomLit> | ref<StringLit> | ref<Tuple>> {};
  struct Primary
      : rule<ref<AnonFn> | ref<NestedExpr> | ref<AtExpr> | ref<List> |
             ref<Tuple> | ref<Map> | ref<Bool> | ref<Bitstring> |
             ref<NamedPrimary> | ref<QuotedAtom> | ref<AtomLit> |
             ref<CaptureInt> | ref<IntegerLit> | ref<HexLit> | ref<OctalLit> |
             ref<BinLit> | ref<FloatLit> | ref<SigilLit> | ref<StringLit> |
             ref<MultiStringLit> | ref<CharlistLit> | ref<MultiCharlistLit> |
             ref<Alias> | ref<CodepointLit> | ref<Nil> | ref<NullaryOperator>> {
  };
  static constexpr auto CallArgItem =
      append<&ast::CallExpr::options>(ref<KeywordOptionRule>) |
      append<&ast::CallExpr::args>(ref<Expression>);
  static constexpr auto NoDoArgItem =
      append<&ast::CallExpr::options>(ref<NoDoKeywordOptionRule>) |
      append<&ast::CallExpr::args>(ref<NoDoExpression>);
  static constexpr auto ParenArgs =
      NLs + option(some(CallArgItem, Comma) + option(Comma) + NLs);
  // A parenthesized attribute call starts at its name. Dot and index
  // suffixes on the attribute value are read by PostfixExpr.
  struct AtExpr : rule<create<ast::AtExpr>(
                      lit<"@"> + NLs +
                      assign<&ast::AtExpr::operand>(
                          (ref<VarRef> +
                           nest<ast::CallExpr, &ast::CallExpr::callee>(
                               gap::none + lit<"("> + ParenArgs + lit<")">)) |
                          ref<Primary>))> {};
  // The last argument takes every operator, suffix and comma that follows.
  static constexpr auto NoParenArgs =
      !gap::none + !lit<".."> +
      ((!(lit<"+"> | lit<"-">)) | &(lit<"+", !s> | lit<"-", !s>)) +
      flag<&ast::CallExpr::noParens>(some(NoDoArgItem, Comma)) +
      !(AnyOperatorTok | lit<"("> | lit<"["> | lit<"."> | lit<",">);
  struct NamedPrimary
      : rule<ref<VarRef> +
             option(nest<ast::CallExpr, &ast::CallExpr::callee>(NoParenArgs))> {
  };
  struct PostfixExpr
      : rule<ref<Primary> +
             many(nest<ast::IndexExpr, &ast::IndexExpr::target>(
                      gap::none + lit<"["> + NLs +
                      assign<&ast::IndexExpr::index>(ref<IndexArg> |
                                                     ref<Expression>) +
                      option(Comma) + NLs + lit<"]">) |
                  nest<ast::CallExpr, &ast::CallExpr::callee>(
                      option(flag<&ast::CallExpr::dotCall>(lit<".">)) +
                      gap::none + lit<"("> + ParenArgs + lit<")">) |
                  (nest<ast::DotExpr, &ast::DotExpr::target>(
                       lit<"."> + NLs +
                       assign<&ast::DotExpr::member>(ref<DotMember>)) +
                   option(nest<ast::CallExpr, &ast::CallExpr::callee>(
                       NoParenArgs))))> {};
  template <bool WithBlock>
  static constexpr auto Operand = [] {
    if constexpr (WithBlock)
      return ref<PostfixExpr> +
             option(nest<ast::BlockCallExpr, &ast::BlockCallExpr::callee>(
                 assign<&ast::BlockCallExpr::block>(ref<DoBlock>)));
    else
      return ref<PostfixExpr>;
  }();
  template <bool WithBlock>
  struct UnaryOpExpr
      : rule<create<ast::UnaryExpr>(
                 assign<&ast::UnaryExpr::op>(lit<"+"> | lit<"-"> | lit<"!"> |
                                             lit<"^"> | ref<NOT> | lit<"~~~">) +
                 NLs +
                 assign<&ast::UnaryExpr::operand>(
                     ref<UnaryOpExpr<WithBlock>>)) |
             Operand<WithBlock>> {};
  struct PIPEOP_OP : rule<as<ast::Operator::pipe_op>(lit<"|>"> + NLs)> {};
  struct TILDEGTGT_OP : rule<as<ast::Operator::tilde_gtgt>(lit<"~>>"> + NLs)> {
  };
  struct TILDEGT_OP : rule<as<ast::Operator::tilde_gt>(lit<"~>"> + NLs)> {};
  struct GT3_OP : rule<as<ast::Operator::gt3>(lit<">>>"> + NLs)> {};
  struct GREATEREQ_OP : rule<as<ast::Operator::greater_eq>(lit<">="> + NLs)> {};
  struct GREATER_OP : rule<as<ast::Operator::greater>(lit<">"> + NLs)> {};

  template <bool WithBlock>
  struct InfixHigh
      : infix<UnaryOpExpr<WithBlock>, ast::BinaryExpr,
              levels(left(as<ast::Operator::power>(lit<"**"> + NLs)),
                     left(as<ast::Operator::multiply>(lit<"*"> + NLs) |
                          as<ast::Operator::divide>(lit<"/"> + NLs)),
                     left(as<ast::Operator::add>(lit<"+"> + NLs) |
                          as<ast::Operator::subtract>(lit<"-"> + NLs)),
                     right(as<ast::Operator::concat3>(lit<"+++"> + NLs) |
                           as<ast::Operator::list_sub3>(lit<"---"> + NLs) |
                           as<ast::Operator::concat>(lit<"++"> + NLs) |
                           as<ast::Operator::list_sub>(lit<"--"> + NLs) |
                           as<ast::Operator::range>(lit<".."> + NLs) |
                           as<ast::Operator::diamond>(lit<"<>"> + NLs)),
                     right(as<ast::Operator::range_step>(lit<"//"> + NLs)),
                     left(as<ast::Operator::xor_>(lit<"^^^"> + NLs)))> {};
  template <bool WithBlock>
  struct MembershipTail
      : rule<ref<UnaryOpExpr<WithBlock>> +
             some(nest<ast::BinaryExpr, &ast::BinaryExpr::left>(
                 assign<&ast::BinaryExpr::op>(
                     as<ast::Operator::in_>(ref<IN> + NLs)) +
                 assign<&ast::BinaryExpr::right>(ref<InfixHigh<WithBlock>>))) +
             !ref<IN>> {};
  template <bool WithBlock>
  struct NegatedMembership
      : rule<create<ast::UnaryExpr>(
            assign<&ast::UnaryExpr::op>(ref<NOT> | lit<"!">) + NLs +
            assign<&ast::UnaryExpr::operand>(ref<MembershipTail<WithBlock>>))> {
  };
  template <bool WithBlock>
  struct MembershipBase
      : rule<ref<NegatedMembership<WithBlock>> | ref<InfixHigh<WithBlock>>> {};
  template <bool WithBlock>
  struct InfixMid
      : infix<MembershipBase<WithBlock>, ast::BinaryExpr,
              levels(
                  left(as<ast::Operator::not_in>(ref<NOT> + ref<IN> + NLs) |
                       as<ast::Operator::in_>(ref<IN> + NLs)),
                  left(ref<PIPEOP_OP> |
                       as<ast::Operator::lt3>(lit<"<<<"> + NLs) | ref<GT3_OP> |
                       as<ast::Operator::ltlt_tilde>(lit<"<<~"> + NLs) |
                       ref<TILDEGTGT_OP> |
                       as<ast::Operator::lt_tilde_gt>(lit<"<~>"> + NLs) |
                       as<ast::Operator::lt_tilde>(lit<"<~"> + NLs) |
                       ref<TILDEGT_OP> |
                       as<ast::Operator::lt_pipe_gt>(lit<"<|>"> + NLs)),
                  left(as<ast::Operator::less_eq>(lit<"<="> + NLs) |
                       ref<GREATEREQ_OP> |
                       as<ast::Operator::less>(lit<"<"> + NLs) |
                       ref<GREATER_OP>),
                  left(as<ast::Operator::strict_equal>(lit<"==="> + NLs) |
                       as<ast::Operator::strict_not_equal>(lit<"!=="> + NLs) |
                       as<ast::Operator::equal>(lit<"=="> + NLs) |
                       as<ast::Operator::not_equal>(lit<"!="> + NLs) |
                       as<ast::Operator::match_op>(lit<"=~"> + NLs)),
                  left(as<ast::Operator::and_and_and>(lit<"&&&"> + NLs) |
                       as<ast::Operator::and_and>(lit<"&&"> + NLs) |
                       as<ast::Operator::and_kw>(ref<AND> + NLs)),
                  left(as<ast::Operator::or_or_or>(lit<"|||"> + NLs) |
                       as<ast::Operator::or_or>(lit<"||"> + NLs) |
                       as<ast::Operator::or_kw>(ref<OR> + NLs)))> {};

  struct CapturedOperatorArity
      : rule<create<ast::BinaryExpr>(
            assign<&ast::BinaryExpr::left>(ref<OperatorLit>) +
            assign<&ast::BinaryExpr::op>(
                as<ast::Operator::divide>(lit<"/"> + NLs)) +
            assign<&ast::BinaryExpr::right>(ref<IntegerLit>))> {};

  template <bool WithBlock>
  struct MatchOperand
      : rule<create<ast::AmpExpr>(
                 ref<CAPTURE_OP> +
                 assign<&ast::AmpExpr::operand>(ref<CapturedOperatorArity> |
                                                ref<AmpWrapExpr<WithBlock>>)) |
             ref<InfixMid<WithBlock>>> {};
  template <bool WithBlock>
  struct AmpWrapExpr
      : infix<MatchOperand<WithBlock>, ast::BinaryExpr,
              right(as<ast::Operator::pattern_match>(lit<"="> + NLs))> {};

  template <bool WithBlock>
  struct TypeExpr
      : infix<AmpWrapExpr<WithBlock>, ast::BinaryExpr,
              levels(right(as<ast::Operator::prepend>(lit<"|"> + NLs)),
                     right(as<ast::Operator::type_op>(lit<"::"> + NLs)))> {};
  // The type variables of a specification: `when a: term, b: var`.
  struct WhenKeywords
      : rule<create<ast::ListExpr>(
            some(append<&ast::ListExpr::keywords>(ref<NoDoKeywordOptionRule>),
                 Comma))> {};
  template <bool WithBlock>
  struct WhenExpr
      : rule<ref<TypeExpr<WithBlock>> +
             option(nest<ast::BinaryExpr, &ast::BinaryExpr::left>(
                 assign<&ast::BinaryExpr::op>(
                     as<ast::Operator::when_op>(ref<WHEN> + NLs)) +
                 assign<&ast::BinaryExpr::right>(
                     ref<WhenKeywords> | ref<WhenExpr<WithBlock>>)))> {};

  template <bool WithBlock>
  struct Expr
      : infix<WhenExpr<WithBlock>, ast::BinaryExpr,
              left(as<ast::Operator::larrow>(lit<"<-"> + NLs) |
                   as<ast::Operator::default_value>(lit<"\\\\"> + NLs))> {};
  using entry = Block;
  using ignored = SPACES;
  using hidden = COMMENT;
};
}  // namespace elixir
