// The javascript language: its grammar.
#pragma once

#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "javascript/IdentifierValue.hpp"
#include "javascript/TemplateValue.hpp"
#include "javascript/ast.hpp"

namespace javascript {

template <bool Yield>
struct FunctionBody;
struct OrdinaryAssignment;
struct FormalParameter;

struct JavaScriptCommon : cursiv::GrammarSpec {
  // A LineTerminator in the gap before the token in hand, comments included:
  // the two separators past ASCII count as ECMAScript counts them.
  static constexpr auto LineBreak =
      gap::has(eol | lit<"\xE2\x80\xA8"> | lit<"\xE2\x80\xA9">);
  static constexpr auto Eos = implied(lit<";">, LineBreak | &lit<"}"> | eof);
  // -- Trivia ----
  static constexpr auto LineTerminator = cr<R"(\r\n\u2028\u2029)">;
  struct WS : terminal<some(cr<R"( \t\v\f\r\n\uFEFF\u2028\u2029)"> | uc::Zs)> {
  };
  struct SL_COMMENT : terminal<lit<"//"> + many(~LineTerminator)> {};
  struct ML_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};
  struct HTML_COMMENT : terminal<lit<"<!--"> + many(~LineTerminator)> {};
  struct HTML_CLOSE_INITIAL : terminal<lit<"-->"> + many(~LineTerminator)> {};
  struct HTML_CLOSE_LINE : terminal<(eol | cr<R"(\u2028\u2029)">)+many(
                                        cr<R"( \t\v\f\uFEFF)"> | uc::Zs) +
                                    lit<"-->"> + many(~LineTerminator)> {};
  struct HASHBANG : terminal<lit<"#!"> + many(~LineTerminator)> {};
  // Keep this restricted two-word prefix indivisible. It must not compete
  // with the identifier statement `async` at an ASI boundary before function.
  static constexpr auto NoLineComment =
      lit<"/*"> + many(cr<R"(^*\r\n\u2028\u2029)"> | lit<"*", !lit<"/">>) +
      lit<"*/">;
  struct ASYNC_FUNCTION
      : terminal<kw<"async"> +
                 many(cr<R"( \t\v\f\uFEFF)"> | uc::Zs | NoLineComment) +
                 kw<"function">> {};

  static constexpr auto IdEscape =
      lit<"\\u"> + (repeat<4>(cr<"0-9a-fA-F">) |
                    (lit<"{"> + some(cr<"0-9a-fA-F">) + lit<"}">));
  static constexpr auto IdStart =
      uc::L | uc::Nl | cr<R"(_$\u1885\u1886\u2118\u212E\u309B\u309C)">;
  static constexpr auto IdContinue =
      IdStart | uc::Mn | uc::Mc | uc::Nd | uc::Pc |
      cr<R"(\u200C\u200D\u00B7\u0387\u1369-\u1371\u19DA\u30FB\uFF65)">;
  static constexpr auto IdChars =
      (IdStart | IdEscape) + many(IdContinue | IdEscape);
  struct RawId : terminal<as<decode_identifier>(IdChars)> {};

  static constexpr auto HardReserved =
      kw<"break"> | kw<"do"> | kw<"instanceof"> | kw<"typeof"> | kw<"case"> |
      kw<"else"> | kw<"new"> | kw<"var"> | kw<"catch"> | kw<"finally"> |
      kw<"return"> | kw<"void"> | kw<"continue"> | kw<"for"> | kw<"switch"> |
      kw<"while"> | kw<"debugger"> | kw<"function"> | kw<"this"> | kw<"with"> |
      kw<"default"> | kw<"if"> | kw<"throw"> | kw<"delete"> | kw<"in"> |
      kw<"try"> | kw<"class"> | kw<"enum"> | kw<"extends"> | kw<"super"> |
      kw<"const"> | kw<"export"> | kw<"import"> | kw<"null"> | kw<"true"> |
      kw<"false">;
  static constexpr auto StrictReserved = HardReserved | kw<"await">;
  // Soft keywords can name identifiers. The expression grammar selects yield by
  // function context, and the validator checks strict and module bindings.
  static constexpr auto SoftReserved =
      kw<"async"> | kw<"as"> | kw<"from"> | kw<"yield"> | kw<"of"> |
      kw<"target"> | kw<"meta"> | kw<"static"> | kw<"let"> | kw<"implements"> |
      kw<"private"> | kw<"public"> | kw<"interface"> | kw<"package"> |
      kw<"protected">;
  static constexpr auto AllKeywords = StrictReserved | SoftReserved;

  // `get`/`set` are never reserved: they lex as a plain identifier, and only
  // what follows tells the accessor introducer from a key apart. Their own
  // terminal, offered both as a key and as the introducer below, same idiom.
  struct GetKwTerm : terminal<kw<"get">> {};
  struct SetKwTerm : terminal<kw<"set">> {};
  // Same idiom: a class member named "static" (`static() {}`) is one
  // reading of the very word that also opens a static block or modifier.
  struct StaticKwTerm : terminal<kw<"static">> {};

  struct PlainId : terminal<as<decode_identifier>(!HardReserved + IdChars)> {};
  struct Ident : rule<assign<&ast::Ident::name>(ref<PlainId> | SoftReserved |
                                                kw<"await">)> {};
  // The same contextual keyword token must be viable for a label as for an
  // expression. Reserved-name checks still apply in strict/async/module code.
  struct LabelIdentifier
      : rule<as<std::string_view>(ref<PlainId> | SoftReserved | kw<"await">)> {
  };
  // Any word, keywords included: `.foo` and `.#foo` both take one -- `assign`
  // reads one part, so the optional `#` is folded into the terminal itself.
  struct PrivateOrName
      : terminal<as<decode_identifier>(option(lit<"#">) + IdChars)> {};
  struct PrivateIdentifier
      : terminal<as<decode_identifier>(lit<"#"> + IdChars)> {};
  // `AllKeywords` stands beside `PrivateOrName` and not only inside it:
  // offered as the sole candidate, a general terminal loses a keyword-shaped
  // word to the specific keyword token at an ambiguous state; offered next
  // to it, either is admitted (see `ModuleExportName`).
  struct MemberName
      : rule<assign<&ast::Ident::name>(ref<PrivateOrName> | AllKeywords)> {};

  // -- Literals ---- A digit separator stands only between two digits: never
  // leading (a dot or a radix prefix must be followed by an actual digit, not
  // "_"), never doubled, never trailing. `X + many(option("_") + X)` is that
  // shape for one digit class X; unguarded, "._" reads as a two-character
  // NUMBER and out-munches the "." of a member access right after an
  // identifier.
  static constexpr auto DecRest = many(option(lit<"_">) + cr<"0-9">);
  static constexpr auto HexRest = many(option(lit<"_">) + cr<"0-9a-fA-F">);
  static constexpr auto OctRest = many(option(lit<"_">) + cr<"0-7">);
  static constexpr auto BinRest = many(option(lit<"_">) + cr<"01">);
  static constexpr auto DecInt = lit<"0"> | (cr<"1-9"> + DecRest);
  static constexpr auto NonOctalDecimal =
      lit<"0"> + many(cr<"0-7">) + cr<"89"> + many(d);
  static constexpr auto DecimalInt = DecInt | NonOctalDecimal;
  static constexpr auto Exponent =
      cr<"eE"> + option(cr<"+-">) + cr<"0-9"> + DecRest;

  struct NUMBER : terminal<(DecimalInt + lit<"."> +
                            option(cr<"0-9"> + DecRest) + option(Exponent)) |
                           (lit<"."> + cr<"0-9"> + DecRest + option(Exponent)) |
                           (DecimalInt + option(Exponent)) |
                           (lit<"0"> + cr<"xX"> + cr<"0-9a-fA-F"> + HexRest) |
                           (lit<"0"> + cr<"oO"> + cr<"0-7"> + OctRest) |
                           (lit<"0"> + cr<"bB"> + cr<"01"> + BinRest) |
                           // Legacy octal: accepted unconditionally.
                           (lit<"0"> + some(cr<"0-7">))> {};

  struct BIGINT
      : terminal<((lit<"0"> + cr<"xX"> + cr<"0-9a-fA-F"> + HexRest) |
                  (lit<"0"> + cr<"oO"> + cr<"0-7"> + OctRest) |
                  (lit<"0"> + cr<"bB"> + cr<"01"> + BinRest) | DecInt) +
                 lit<"n">> {};

  // Escapes are not decoded, only kept from hiding the closing quote.
  static constexpr auto EscapeSeq = lit<"\\"> + (eol | any);
  struct STRING
      : terminal<(lit<"\""> + many(EscapeSeq | cr<R"(^"\\\r\n)">) + lit<"\"">) |
                 (lit<"'"> + many(EscapeSeq | cr<R"(^'\\\r\n)">) + lit<"'">)> {
  };

  static constexpr auto RegexBackslash = lit<"\\"> + ~LineTerminator;
  static constexpr auto RegexClass =
      lit<"["> + many(RegexBackslash | ~(LineTerminator | cr<R"(\\])">)) +
      lit<"]">;
  struct REGEX : terminal<lit<"/"> +
                          (RegexBackslash | RegexClass |
                           ~(LineTerminator | cr<R"(*\\/[)">)) +
                          many(RegexBackslash | RegexClass |
                               ~(LineTerminator | cr<R"(\\/[)">)) +
                          lit<"/"> + many(cr<"a-zA-Z">)> {};

  // Template text, fused to the delimiters around it, as the specification's
  // lexical grammar reads it: a terminal may not match empty, and a skip()
  // region cannot open on a token reached from a shared parser state such as
  // "just finished an Expression". Fused to what ends it too, the text after
  // an interpolation is never as short as a bare "}", which a state merged
  // with a block's end would read instead. `$` alone stays text, `$` before `{`
  // does not (single-byte guard).
  static constexpr auto TplRun =
      many((lit<"\\"> + any) | cr<R"(^`$\\)"> | lit<"$", !cr<"{">>);
  struct TplNoSub : terminal<as<drop_ends<1>>(lit<"`"> + TplRun + lit<"`">)> {};
  struct TplHead : terminal<as<drop_ends<2>>(lit<"`"> + TplRun + lit<"${">)> {};
  struct TplMiddle : terminal<as<drop_ends<2>>(lit<"}"> + TplRun + lit<"${">)> {
  };
  struct TplTail : terminal<as<drop_ends<1>>(lit<"}"> + TplRun + lit<"`">)> {};

  // -- Primary expressions ----
  struct ThisExpr_ : rule<create<ast::ThisExpr>(kw<"this">)> {};
  struct SuperExpr_ : rule<create<ast::SuperExpr>(kw<"super">)> {};
  // Meta-property names are literal words: escaped spellings are not legal.
  struct NewTargetExpr_
      : rule<create<ast::NewTargetExpr>(
            kw<"new"> + lit<"."> +
            assign<&ast::NewTargetExpr::property>(
                create<ast::Ident>(assign<&ast::Ident::name>(kw<"target">))))> {
  };
  struct ImportMetaExpr_
      : rule<create<ast::ImportMetaExpr>(
            kw<"import"> + lit<"."> +
            assign<&ast::ImportMetaExpr::property>(
                create<ast::Ident>(assign<&ast::Ident::name>(kw<"meta">))))> {};
  struct NullLit_ : rule<create<ast::NullLit>(kw<"null">)> {};
  struct BOOL_TOK : terminal<as<bool>(kw<"true"> | kw<"false">)> {};
  struct BoolLit_ : rule<assign<&ast::BoolLit::value>(ref<BOOL_TOK>)> {};
  struct NumberLit_ : rule<assign<&ast::NumberLit::text>(ref<NUMBER>)> {};
  struct BigIntLit_ : rule<assign<&ast::BigIntLit::text>(ref<BIGINT>)> {};
  struct StringLiteral : rule<assign<&ast::StringLit::text>(ref<STRING>)> {};
  struct RegexLit_ : rule<assign<&ast::RegexLit::text>(ref<REGEX>)> {};

  // -- Member / call / new chain ----
  static constexpr auto Spread = lit<"...">;

  static constexpr auto PowerOp = lit<"**", !cr<"=">>;

  static constexpr auto RelationalOp =
      lit<"<="> | lit<">="> | lit<"<", !cr<"=<">> | lit<">", !cr<"=>">> |
      kw<"instanceof"> | kw<"in">;

  // Methods mark the opening parenthesis before reading the same parameter
  // tail.
  template <auto Ptr>
  static constexpr auto ParamTailFor =
      option(some(append<Ptr>(ref<FormalParameter>), lit<",">) +
             option(lit<",">)) +
      lit<")">;
  template <auto Ptr>
  static constexpr auto ParamListFor = lit<"("> + ParamTailFor<Ptr>;
  static constexpr auto ParamList = ParamListFor<&ast::FunctionExpr::params>;

  template <bool Generator>
  static constexpr auto FunctionExprTail =
      option(assign<&ast::FunctionExpr::name>(ref<RawId>)) + ParamList +
      assign<&ast::FunctionExpr::body>(ref<FunctionBody<Generator>>);
  struct FunctionExpr_
      : rule<create<ast::FunctionExpr>(
            (flag<&ast::FunctionExpr::isAsync>(ref<ASYNC_FUNCTION>) |
             kw<"function">)+((flag<&ast::FunctionExpr::isGenerator>(lit<"*">) +
                               FunctionExprTail<true>) |
                              FunctionExprTail<false>))> {};

  // `get`/`set` are keys too, through their own terminal (declared above,
  // shared with the accessor introducer below): one token, and what follows
  // decides between the two readings. Every keyword is a key as well:
  // `RawId` loses to the keyword token wherever a state reads both.
  struct PropKeyIdent
      : rule<create<ast::Ident>(assign<&ast::Ident::name>(
            ref<RawId> | AllKeywords | ref<GetKwTerm> | ref<SetKwTerm>))> {};
  static constexpr auto PropKey = ref<PropKeyIdent> | ref<StringLiteral> |
                                  ref<NumberLit_> | ref<BigIntLit_>;

  struct AccessorBody : rule<create<ast::FunctionExpr>(
                            ParamList + assign<&ast::FunctionExpr::body>(
                                            ref<FunctionBody<false>>))> {};
  template <bool Generator>
  struct MethodBodyTail
      : rule<create<ast::FunctionExpr>(
            ParamTailFor<&ast::FunctionExpr::params> +
            assign<&ast::FunctionExpr::body>(ref<FunctionBody<Generator>>))> {};

  // -- Classes ----
  // `get`, `set`, `static` and `async` name a member only before `(`, `=`, `;`
  // or `}`; before a word they are the modifier, and the name reading is dead
  // there.
  struct ClassMemberKeyIdent
      : rule<create<ast::Ident>(
                 assign<&ast::Ident::name>(ref<PrivateOrName>))  //
             | (create<ast::Ident>(assign<&ast::Ident::name>(
                    ref<GetKwTerm> | ref<SetKwTerm> | ref<StaticKwTerm> |
                    kw<"async">)) +
                (&(lit<"("> | lit<"="> | lit<";"> | lit<"}">) | LineBreak))> {};

  template <bool Generator, auto Name>
  static constexpr auto FunctionDeclarationTail =
      Name + ParamListFor<&ast::FunctionDecl::params> +
      assign<&ast::FunctionDecl::body>(ref<FunctionBody<Generator>>);
  template <auto Name>
  static constexpr auto FunctionDeclarationBody =
      (flag<&ast::FunctionDecl::isAsync>(ref<ASYNC_FUNCTION>) |
       kw<"function">)+((flag<&ast::FunctionDecl::isGenerator>(lit<"*">) +
                         FunctionDeclarationTail<true, Name>) |
                        FunctionDeclarationTail<false, Name>);
  static constexpr auto DeclaredName =
      assign<&ast::FunctionDecl::name>(ref<RawId>);
  struct FunctionDeclaration
      : rule<create<ast::FunctionDecl>(FunctionDeclarationBody<DeclaredName>)> {
  };
  struct DefaultFunctionDeclaration
      : rule<create<ast::FunctionDecl>(
            FunctionDeclarationBody<option(DeclaredName)>)> {};

  static constexpr auto VarKind = kw<"var"> | kw<"let"> | kw<"const">;

  struct EmptyStatement : rule<create<ast::EmptyStmt>(lit<";">)> {};

  struct ContinueStatement
      : rule<create<ast::ContinueStmt>(
            kw<"continue"> +
            option(!LineBreak +
                   assign<&ast::ContinueStmt::label>(ref<LabelIdentifier>)) +
            Eos)> {};

  struct BreakStatement
      : rule<create<ast::BreakStmt>(
            kw<"break"> +
            option(!LineBreak +
                   assign<&ast::BreakStmt::label>(ref<LabelIdentifier>)) +
            Eos)> {};

  struct DebuggerStatement
      : rule<create<ast::DebuggerStmt>(kw<"debugger"> + Eos)> {};

  // -- Modules ----
  struct ModuleExportName
      : rule<as<std::string_view>(ref<RawId> | AllKeywords | ref<STRING>)> {};

  struct ImportSpecifier
      : rule<create<ast::ImportSpecifier>(
            assign<&ast::ImportSpecifier::imported>(ref<ModuleExportName>) +
            option(kw<"as"> + assign<&ast::ImportSpecifier::local>(
                                  ref<RawId> | AllKeywords)))> {};

  static constexpr auto ImportNamedList =
      lit<"{"> +
      option(append<&ast::ImportStmt::specifiers>(ref<ImportSpecifier>) +
             many(lit<","> +
                  append<&ast::ImportStmt::specifiers>(ref<ImportSpecifier>)) +
             option(lit<",">)) +
      lit<"}">;

  // The bare default import ("import a from...") folds into this same rule
  // (a plain identifier, no "as") rather than needing one of its own.
  struct ImportNamespace
      : rule<create<ast::ImportSpecifier>(
            (flag<&ast::ImportSpecifier::isNamespace>(lit<"*">) + kw<"as"> +
             assign<&ast::ImportSpecifier::local>(ref<RawId>))  //
            | assign<&ast::ImportSpecifier::local>(ref<RawId>))> {};

  // `imported` stays empty: that (with `isNamespace` false) is what marks a
  // default specifier, the same way ImportNamespace leaves it empty too.
  struct ImportDefault
      : rule<assign<&ast::ImportSpecifier::local>(ref<RawId>)> {};

  struct ImportAttribute
      : rule<assign<&ast::ImportAttribute::key>(ref<ModuleExportName>) +
             lit<":"> + assign<&ast::ImportAttribute::value>(ref<STRING>)> {};

  template <auto Ptr>
  static constexpr auto ImportAttributes =
      option(kw<"with"> + lit<"{"> +
             many(append<Ptr>(ref<ImportAttribute>), lit<",">) +
             option(lit<",">) + lit<"}">);

  struct ImportStatement
      : rule<create<ast::ImportStmt>(
            kw<"import"> +
            ((option(append<&ast::ImportStmt::specifiers>(ref<ImportDefault>) +
                     lit<",">) +
              (append<&ast::ImportStmt::specifiers>(ref<ImportNamespace>)  //
               | ImportNamedList) +
              kw<"from"> + assign<&ast::ImportStmt::source>(ref<STRING>) +
              ImportAttributes<&ast::ImportStmt::attributes> + Eos)  //
             | (assign<&ast::ImportStmt::source>(ref<STRING>) +
                ImportAttributes<&ast::ImportStmt::attributes> + Eos)))> {};

  struct ExportSpecifier
      : rule<create<ast::ExportSpecifier>(
            assign<&ast::ExportSpecifier::local>(ref<ModuleExportName>) +
            option(kw<"as"> + assign<&ast::ExportSpecifier::exported>(
                                  ref<ModuleExportName>)))> {};

  static constexpr auto ExportNamedList =
      lit<"{"> +
      option(append<&ast::ExportStmt::specifiers>(ref<ExportSpecifier>) +
             many(lit<","> +
                  append<&ast::ExportStmt::specifiers>(ref<ExportSpecifier>)) +
             option(lit<",">)) +
      lit<"}">;

  struct ExportStarSpecifier
      : rule<assign<&ast::ExportSpecifier::exported>(ref<ModuleExportName>)> {};
};

// The ECMAScript Yield parameter follows expressions and statements until a
// function boundary.
template <bool Yield>
struct JavaScriptSyntax : JavaScriptCommon {
  static consteval auto identifier() {
    if constexpr (Yield)
      return !kw<"yield"> + ref<Ident>;
    else
      return ref<Ident>;
  }
  struct Expression;
  struct AssignExpr;
  struct ConditionalExpr;
  struct BinaryExpr;
  struct LogicalOrExpr;
  struct CoalesceExpr;
  struct BitwiseOrExpr;
  struct UnaryExpr;
  struct UpdateExpr;
  struct PrimaryExpr;
  struct NewExpr_;
  struct ArrowFunctionExpr_;
  struct ClassExpr_;
  struct ArrayLiteral;
  struct ObjectLiteral;
  struct Statement;
  struct BlockStmt_;
  struct Assignable;

  // -- Templates (tag stays null for the untagged use in PrimaryExpr) ----
  // The text is all in the terminals: an interpolation's expression gets the
  // grammar's ordinary trivia.
  static consteval auto templateBody() {
    return append<&ast::TemplateLit::quasis>(ref<TplNoSub>) |
           (append<&ast::TemplateLit::quasis>(ref<TplHead>) +
            append<&ast::TemplateLit::expressions>(ref<Expression>) +
            many(append<&ast::TemplateLit::quasis>(ref<TplMiddle>) +
                 append<&ast::TemplateLit::expressions>(ref<Expression>)) +
            append<&ast::TemplateLit::quasis>(ref<TplTail>));
  }
  struct TemplateLiteral : rule<create<ast::TemplateLit>(templateBody())> {};

  struct Literal : rule<ref<NullLit_> | ref<BoolLit_> | ref<StringLiteral> |
                        ref<TemplateLiteral> | ref<RegexLit_> |
                        ref<BigIntLit_> | ref<NumberLit_>> {};

  struct ParenExpr : rule<lit<"("> + ref<Expression> + lit<")">> {};

  struct YieldExpr_
      : rule<create<ast::YieldExpr>(
            kw<"yield"> +
            option(!LineBreak +
                   option(flag<&ast::YieldExpr::delegate>(lit<"*">)) +
                   assign<&ast::YieldExpr::argument>(ref<AssignExpr>)))> {};

  struct ImportCallExpr_
      : rule<create<ast::ImportCallExpr>(
            kw<"import"> + lit<"("> +
            assign<&ast::ImportCallExpr::source>(ref<AssignExpr>) +
            option(lit<","> + option(assign<&ast::ImportCallExpr::options>(
                                         ref<AssignExpr>) +
                                     option(lit<",">))) +
            lit<")">)> {};

  struct PrimaryExpr
      : rule<ref<ThisExpr_> | ref<SuperExpr_> | ref<NewTargetExpr_> |
             ref<Literal> | ref<ArrayLiteral> | ref<ObjectLiteral> |
             ref<ParenExpr> | ref<FunctionExpr_> | ref<ClassExpr_> |
             ref<ImportCallExpr_> | ref<ImportMetaExpr_> | identifier()> {};
  struct SpreadArg
      : rule<create<ast::Spread>(
            Spread + assign<&ast::Spread::argument>(ref<AssignExpr>))> {};
  static consteval auto oneArg() { return ref<SpreadArg> | ref<AssignExpr>; }

  template <bool Optional>
  static consteval auto memberTail() {
    constexpr auto computed =
        flag<&ast::MemberExpr::computed>(lit<"[">) +
        assign<&ast::MemberExpr::property>(ref<Expression>) + lit<"]">;
    constexpr auto named = assign<&ast::MemberExpr::property>(ref<MemberName>);
    if constexpr (Optional)
      return nest<ast::MemberExpr, &ast::MemberExpr::object>(
          flag<&ast::MemberExpr::optional>(lit<"?.">) + (computed | named));
    else
      return nest<ast::MemberExpr, &ast::MemberExpr::object>(
          computed | (lit<"."> + named));
  }

  static consteval auto callArguments() {
    return lit<"("> +
           option(append<&ast::CallExpr::args>(oneArg()) +
                  many(lit<","> + append<&ast::CallExpr::args>(oneArg())) +
                  option(lit<",">)) +
           lit<")">;
  }
  static consteval auto newArguments() {
    return lit<"("> +
           option(append<&ast::NewExpr::args>(oneArg()) +
                  many(lit<","> + append<&ast::NewExpr::args>(oneArg())) +
                  option(lit<",">)) +
           lit<")">;
  }

  struct MemberOnlyExpr
      : rule<(ref<PrimaryExpr> | ref<NewExpr_>)+many(memberTail<false>()) +
             !(lit<"."> | lit<"[">)> {};

  // A `(` after `new X` is X's arguments, never a call on the bare `new X`.
  struct NewExpr_
      : rule<create<ast::NewExpr>(
            kw<"new"> + assign<&ast::NewExpr::callee>(ref<MemberOnlyExpr>) +
            (newArguments() | !(lit<"("> | lit<"?.">)))> {};

  static consteval auto optionalTail() {
    return memberTail<true>() |
           nest<ast::CallExpr, &ast::CallExpr::callee>(
               flag<&ast::CallExpr::optional>(lit<"?.">) + callArguments());
  }

  static consteval auto callTail() {
    return memberTail<false>() |
           nest<ast::CallExpr, &ast::CallExpr::callee>(callArguments());
  }

  // `(`, `[` and a template always go on with a chain, even across a line
  // break.
  static constexpr auto EndOfChain =
      !(lit<"("> | lit<"["> | ref<TplNoSub> | ref<TplHead>);
  struct CallChain
      : rule<(ref<PrimaryExpr> | ref<NewExpr_>)+many(
                 callTail() | nest<ast::TemplateLit, &ast::TemplateLit::tag>(
                                  templateBody())) +
             EndOfChain> {};

  // UpdateExpression: a chain, with a postfix operator on its line (`a \n ++b`
  // is two statements) or with optional parts, which take neither an update
  // operator nor a template; or prefix `++`/`--` of a full unary expression --
  // the only unary forms `**` accepts on its left (`++x ** 2` parses,
  // `-x ** 2`/`typeof x ** 2`/... are a SyntaxError below).
  struct UpdateExpr
      : rule<create<ast::PrefixUpdateExpr>(
                 assign<&ast::PrefixUpdateExpr::op>(lit<"++"> | lit<"--">) +
                 assign<&ast::PrefixUpdateExpr::operand>(ref<UnaryExpr>))  //
             | (ref<CallChain> +
                option(nest<ast::PostfixUpdateExpr,
                            &ast::PostfixUpdateExpr::operand>(
                           !LineBreak + assign<&ast::PostfixUpdateExpr::op>(
                                            lit<"++"> | lit<"--">)) |
                       (optionalTail() + many(callTail() | optionalTail()) +
                        EndOfChain)))> {};

  // -- Unary chain ----
  struct PrefixedExpr
      : rule<create<ast::UnaryExpr>(
                 assign<&ast::UnaryExpr::op>(kw<"delete"> | kw<"void"> |
                                             kw<"typeof">) +
                 assign<&ast::UnaryExpr::operand>(ref<UnaryExpr>))  //
             | create<ast::UnaryExpr>(
                   assign<&ast::UnaryExpr::op>(lit<"+", !cr<"+=">> |
                                               lit<"-", !cr<"-=">> | lit<"~"> |
                                               lit<"!", !cr<"=">>) +
                   assign<&ast::UnaryExpr::operand>(ref<UnaryExpr>))  //
             | create<ast::AwaitExpr>(
                   kw<"await"> +
                   assign<&ast::AwaitExpr::operand>(ref<UnaryExpr>))> {};
  struct UnaryExpr : rule<ref<PrefixedExpr> | ref<UpdateExpr>> {};
  struct PowerOperand : rule<(ref<PrefixedExpr> + !PowerOp) | ref<UpdateExpr>> {
  };

  // -- Binary ladder (one table, tightest to loosest, `**` through shifts) --
  // Every operator that is a textual prefix of another one defined in a
  // DIFFERENT rule (AssignExpr's `=`, `**=`, ...) carries a guard: maximal
  // munch is automatic within one infix<> table, never across two.
  struct ShiftExpr
      : infix<PowerOperand, ast::BinaryExpr,
              levels(right(PowerOp),
                     left(lit<"*", !cr<"*=">> | lit<"/", !cr<"=">> |
                          lit<"%", !cr<"=">>),
                     left(lit<"+", !cr<"+=">> | lit<"-", !cr<"-=">>),
                     left(lit<"<<", !cr<"=">> | lit<">>>", !cr<"=">> |
                          lit<">>", !cr<"=>">>))> {};
  struct PrivateBrandExpr
      : rule<create<ast::BinaryExpr>(
            assign<&ast::BinaryExpr::left>(create<ast::Ident>(
                assign<&ast::Ident::name>(ref<PrivateIdentifier>))) +
            assign<&ast::BinaryExpr::op>(kw<"in">) +
            assign<&ast::BinaryExpr::right>(ref<ShiftExpr>))> {};
  // A private-brand test, or a shift expression; the brand may begin an
  // operand but not follow a relational operator.
  struct RelationalOperand : rule<ref<PrivateBrandExpr> | ref<ShiftExpr>> {};

  struct BitwiseOrExpr
      : infix<RelationalOperand, ast::BinaryExpr,
              levels(left(RelationalOp + !ref<PrivateIdentifier>),
                     left(lit<"==="> | lit<"!=="> | lit<"==", !cr<"=">> |
                          lit<"!=", !cr<"=">>),
                     left(lit<"&", !cr<"&=">>), left(lit<"^", !cr<"=">>),
                     left(lit<"|", !cr<"|=">>))> {};

  // ShortCircuitExpression: `??` never mixes with `&&`/`||` without
  // parentheses in real ECMAScript (a SyntaxError either way round) -- each
  // is its own table over BitwiseOrExpr rather than a further rung of one
  // shared ladder.
  struct LogicalOrExpr
      : infix<BitwiseOrExpr, ast::BinaryExpr,
              levels(left(lit<"&&", !cr<"=">>), left(lit<"||", !cr<"=">>))> {};

  // At least one `??`: a bare operand is LogicalOrExpr's alone, and an
  // operand two rules read is a cell the parser must decide, once per operand.
  struct CoalesceExpr
      : rule<ref<BitwiseOrExpr> +
             some(nest<ast::BinaryExpr, &ast::BinaryExpr::left>(
                 assign<&ast::BinaryExpr::op>(lit<"??", !cr<"=">>) +
                 assign<&ast::BinaryExpr::right>(ref<BitwiseOrExpr>)))> {};

  struct BinaryExpr : rule<ref<LogicalOrExpr> | ref<CoalesceExpr>> {};

  static consteval auto assignmentForms() {
    if constexpr (Yield)
      return ref<ArrowFunctionExpr_> | ref<YieldExpr_>;
    else
      return ref<ArrowFunctionExpr_>;
  }

  struct ConditionalExpr
      : rule<create<ast::ConditionalExpr>(
                 assign<&ast::ConditionalExpr::test>(ref<BinaryExpr>) +
                 lit<"?", !cr<".?">> +
                 assign<&ast::ConditionalExpr::consequent>(ref<AssignExpr>) +
                 lit<":"> +
                 assign<&ast::ConditionalExpr::alternate>(ref<AssignExpr>))  //
             | ref<BinaryExpr>
             // An arrow or a yield is an assignment expression, as the
             // specification ranks them: no operator or tail follows one.
             | assignmentForms()> {};

  struct AssignExpr
      : infix<ConditionalExpr, ast::AssignExpr,
              right(lit<"=", !cr<"=>">> | lit<"*="> | lit<"/="> | lit<"%="> |
                    lit<"+="> | lit<"-="> | lit<"<<="> | lit<">>>="> |
                    lit<">>="> | lit<"&="> | lit<"^="> | lit<"|="> |
                    lit<"**="> |
                    lit<"?"
                        "?="> |
                    lit<"&&="> | lit<"||=">),
              &ast::AssignExpr::target, &ast::AssignExpr::op,
              &ast::AssignExpr::value> {};

  struct Expression : infix<AssignExpr, ast::BinaryExpr, left(lit<",">)> {};

  // -- Functions ----
  struct ParamItem
      : rule<create<ast::Param>(flag<&ast::Param::rest>(Spread) +
                                assign<&ast::Param::pattern>(ref<AssignExpr>) +
                                !lit<",">)  // A rest parameter cannot have a
                                            // following comma.
             | create<ast::Param>(
                   assign<&ast::Param::pattern>(ref<Assignable>) +
                   option(lit<"="> + assign<&ast::Param::defaultValue>(
                                         ref<AssignExpr>)))> {};

  struct ArrowSingleParam : rule<assign<&ast::Param::pattern>(identifier())> {};

  static consteval auto arrowParams() {
    return (lit<"("> +
            option(append<&ast::ArrowFunctionExpr::params>(ref<ParamItem>) +
                   many(lit<","> + append<&ast::ArrowFunctionExpr::params>(
                                       ref<ParamItem>)) +
                   option(lit<",">)) +
            lit<")">)  //
           | append<&ast::ArrowFunctionExpr::params>(ref<ArrowSingleParam>);
  }

  struct ArrowFunctionExpr_
      : rule<create<ast::ArrowFunctionExpr>(
            option(flag<&ast::ArrowFunctionExpr::isAsync>(kw<"async">) +
                   !LineBreak) +
            arrowParams() + !LineBreak + lit<"=>"> +
            (assign<&ast::ArrowFunctionExpr::block>(
                 ref<FunctionBody<false>>)  //
                                            // ConciseBody: [lookahead != {] --
                                            // a brace after `=>` opens a block,
                                            // never an object literal.
             | (!lit<"{"> + assign<&ast::ArrowFunctionExpr::exprBody>(
                                ref<OrdinaryAssignment>))))> {};

  // -- Array / object literals ----
  struct ArrayLiteral
      : rule<create<ast::ArrayLit>(
            lit<"["> +
            many(append<&ast::ArrayLit::elements>(create<ast::ArraySlot>(
                option(assign<&ast::ArraySlot::value>(oneArg())) + lit<",">))) +
            option(append<&ast::ArrayLit::elements>(create<ast::ArraySlot>(
                assign<&ast::ArraySlot::value>(oneArg())))) +
            lit<"]">)> {};
  static consteval auto propName() {
    return (flag<&ast::Prop::computed>(lit<"[">) +
            assign<&ast::Prop::key>(ref<AssignExpr>) + lit<"]">)  //
           | assign<&ast::Prop::key>(PropKey);
  }
  template <bool Generator>
  static constexpr auto PropMethod =
      propName() + flag<&ast::Prop::isMethod>(lit<"(">) +
      assign<&ast::Prop::value>(ref<MethodBodyTail<Generator>>);

  struct Property
      : rule<create<ast::Prop>(
            (propName() + lit<":"> +
             assign<&ast::Prop::value>(ref<AssignExpr>))  //
            | (option(flag<&ast::Prop::isAsync>(kw<"async">) + !LineBreak) +
               ((flag<&ast::Prop::isGenerator>(lit<"*">) + PropMethod<true>) |
                PropMethod<false>))  //
            | (flag<&ast::Prop::isGetter>(ref<GetKwTerm>) + propName() +
               assign<&ast::Prop::value>(ref<AccessorBody>))  //
            | (flag<&ast::Prop::isSetter>(ref<SetKwTerm>) + propName() +
               assign<&ast::Prop::value>(ref<AccessorBody>))  //
            |
            assign<&ast::Prop::value>(
                ref<SpreadArg> |
                identifier() +
                    option(nest<ast::AssignExpr, &ast::AssignExpr::target>(
                        assign<&ast::AssignExpr::op>(lit<"=", !cr<"=>">>) +
                        assign<&ast::AssignExpr::value>(ref<AssignExpr>)))))> {
  };

  struct ObjectLiteral
      : rule<create<ast::ObjectLit>(
            lit<"{"> +
            option(append<&ast::ObjectLit::properties>(ref<Property>) +
                   many(lit<","> +
                        append<&ast::ObjectLit::properties>(ref<Property>)) +
                   option(lit<",">)) +
            lit<"}">)> {};
  static consteval auto classMemberKey() {
    return (flag<&ast::ClassMember::computed>(lit<"[">) +
            assign<&ast::ClassMember::key>(ref<AssignExpr>) + lit<"]">)  //
           | assign<&ast::ClassMember::key>(ref<ClassMemberKeyIdent> |
                                            ref<StringLiteral> |
                                            ref<NumberLit_> | ref<BigIntLit_>);
  }

  template <bool Generator>
  static constexpr auto ClassMethod =
      classMemberKey() + flag<&ast::ClassMember::isMethod>(lit<"(">) +
      assign<&ast::ClassMember::value>(ref<MethodBodyTail<Generator>>);

  struct ClassMember
      : rule<
            // A static initialisation block: only this alternative can
            // continue with "{" right after (bare) "static", so no lookahead
            // is needed to keep it apart from the modifier below.
            create<ast::ClassMember>(
                flag<&ast::ClassMember::isStatic>(ref<StaticKwTerm>) +
                assign<&ast::ClassMember::staticBlock>(
                    ref<FunctionBody<false>>))  //
            // A method, getter or setter, optionally static.
            | create<ast::ClassMember>(
                  option(flag<&ast::ClassMember::isStatic>(ref<StaticKwTerm> +
                                                           !lit<"{">)) +
                  ((option(flag<&ast::ClassMember::isAsync>(kw<"async">) +
                           !LineBreak) +
                    ((flag<&ast::ClassMember::isGenerator>(lit<"*">) +
                      ClassMethod<true>) |
                     ClassMethod<false>))  //
                   | (flag<&ast::ClassMember::isGetter>(ref<GetKwTerm>) +
                      classMemberKey() +
                      assign<&ast::ClassMember::value>(ref<AccessorBody>))  //
                   | (flag<&ast::ClassMember::isSetter>(ref<SetKwTerm>) +
                      classMemberKey() +
                      assign<&ast::ClassMember::value>(ref<AccessorBody>))))  //
            // A field, optionally static.
            | create<ast::ClassMember>(
                  option(flag<&ast::ClassMember::isStatic>(ref<StaticKwTerm> +
                                                           !lit<"{">)) +
                  classMemberKey() +
                  option(lit<"="> + assign<&ast::ClassMember::value>(
                                        ref<OrdinaryAssignment>)) +
                  Eos)> {};

  static consteval auto classBody() {
    return lit<"{"> +
           many(append<&ast::ClassExpr::members>(ref<ClassMember>) | lit<";">) +
           lit<"}">;
  }

  struct ClassExpr_
      : rule<create<ast::ClassExpr>(
            kw<"class"> + option(assign<&ast::ClassExpr::name>(ref<RawId>)) +
            option(kw<"extends"> +
                   assign<&ast::ClassExpr::superClass>(ref<UnaryExpr>)) +
            classBody())> {};

  static consteval auto classDeclarationTail() {
    return option(kw<"extends"> +
                  assign<&ast::ClassDecl::superClass>(ref<UnaryExpr>)) +
           lit<"{"> +
           many(append<&ast::ClassDecl::members>(ref<ClassMember>) | lit<";">) +
           lit<"}">;
  }
  struct ClassDeclaration
      : rule<create<ast::ClassDecl>(kw<"class"> +
                                    assign<&ast::ClassDecl::name>(ref<RawId>) +
                                    classDeclarationTail())> {};
  struct DefaultClassDeclaration
      : rule<create<ast::ClassDecl>(
            kw<"class"> + option(assign<&ast::ClassDecl::name>(ref<RawId>)) +
            classDeclarationTail())> {};

  // -- Assignable (var/let/const target, parameter, for-in/of target) ----
  struct Assignable
      : rule<identifier() | ref<ArrayLiteral> | ref<ObjectLiteral>> {};

  // -- Statements ---- ASI as the specification reads it: a semicolon is
  // inserted where the next token is refused behind a line break, before `}`
  // or at the end; the restricted productions (return, break, continue, throw,
  // yield, postfix update, arrow) refuse a line break with `!LineBreak`.

  struct Declarator_ : rule<create<ast::Declarator>(
                           assign<&ast::Declarator::id>(ref<Assignable>) +
                           option(lit<"="> + assign<&ast::Declarator::init>(
                                                 ref<AssignExpr>)))> {};

  struct VarDeclList
      : rule<create<ast::VarDecl>(
            assign<&ast::VarDecl::kind>(VarKind) +
            some(append<&ast::VarDecl::declarations>(ref<Declarator_>),
                 lit<",">))> {};

  struct VariableStatement : rule<ref<VarDeclList> + Eos> {};

  // What opens a declaration opens no expression statement.
  static constexpr auto DeclarationStart =
      kw<"class"> | kw<"function"> | ref<ASYNC_FUNCTION>;
  struct ExpressionStatement
      : rule<create<ast::ExprStmt>(
            assign<&ast::ExprStmt::expression>(ref<Expression>) + Eos)> {};

  struct BlockStmt_
      : rule<create<ast::BlockStmt>(
            lit<"{"> + many(append<&ast::BlockStmt::body>(ref<Statement>)) +
            lit<"}">)> {};

  struct IfStatement
      : rule<create<ast::IfStmt>(
            kw<"if"> + lit<"("> + assign<&ast::IfStmt::test>(ref<Expression>) +
            lit<")"> + assign<&ast::IfStmt::consequent>(ref<Statement>) +
            option(commit(kw<"else">,
                          assign<&ast::IfStmt::alternate>(ref<Statement>))))> {
  };

  struct DoWhileStatement
      : rule<create<ast::DoWhileStmt>(
            kw<"do"> + assign<&ast::DoWhileStmt::body>(ref<Statement>) +
            kw<"while"> + lit<"("> +
            assign<&ast::DoWhileStmt::test>(ref<Expression>) + lit<")"> +
            Eos)> {};

  struct WhileStatement
      : rule<create<ast::WhileStmt>(
            kw<"while"> + lit<"("> +
            assign<&ast::WhileStmt::test>(ref<Expression>) + lit<")"> +
            assign<&ast::WhileStmt::body>(ref<Statement>))> {};

  struct ForClassicStatement
      : rule<create<ast::ForStmt>(
            kw<"for"> + lit<"("> +
            option(assign<&ast::ForStmt::initDecl>(ref<VarDeclList>) |
                   assign<&ast::ForStmt::initExpr>(ref<Expression>)) +
            lit<";"> + option(assign<&ast::ForStmt::test>(ref<Expression>)) +
            lit<";"> + option(assign<&ast::ForStmt::update>(ref<Expression>)) +
            lit<")"> + assign<&ast::ForStmt::body>(ref<Statement>))> {};

  struct ForBindingDeclarator
      : rule<assign<&ast::Declarator::id>(ref<Assignable>)> {};
  struct ForBindingDecl
      : rule<create<ast::VarDecl>(
            assign<&ast::VarDecl::kind>(VarKind) +
            append<&ast::VarDecl::declarations>(ref<ForBindingDeclarator>))> {};

  struct ForInStatement
      : rule<create<ast::ForInStmt>(
            kw<"for"> + lit<"("> +
            (assign<&ast::ForInStmt::leftDecl>(ref<ForBindingDecl>)  //
             | assign<&ast::ForInStmt::leftExpr>(ref<UnaryExpr>)) +
            kw<"in"> + assign<&ast::ForInStmt::right>(ref<Expression>) +
            lit<")"> + assign<&ast::ForInStmt::body>(ref<Statement>))> {};

  struct ForOfStatement
      : rule<create<ast::ForOfStmt>(
            kw<"for"> + option(flag<&ast::ForOfStmt::isAwait>(kw<"await">)) +
            lit<"("> +
            (assign<&ast::ForOfStmt::leftDecl>(ref<ForBindingDecl>)  //
             | assign<&ast::ForOfStmt::leftExpr>(ref<UnaryExpr>)) +
            kw<"of"> + assign<&ast::ForOfStmt::right>(ref<AssignExpr>) +
            lit<")"> + assign<&ast::ForOfStmt::body>(ref<Statement>))> {};

  struct IterationStatement
      : rule<ref<DoWhileStatement> | ref<WhileStatement> | ref<ForOfStatement> |
             ref<ForInStatement> | ref<ForClassicStatement>> {};

  struct ReturnStatement
      : rule<create<ast::ReturnStmt>(
            kw<"return"> +
            option(!LineBreak +
                   assign<&ast::ReturnStmt::argument>(ref<Expression>)) +
            Eos)> {};

  struct ThrowStatement
      : rule<create<ast::ThrowStmt>(
            kw<"throw"> + !LineBreak +
            assign<&ast::ThrowStmt::argument>(ref<Expression>) + Eos)> {};

  struct WithStatement
      : rule<create<ast::WithStmt>(
            kw<"with"> + lit<"("> +
            assign<&ast::WithStmt::object>(ref<Expression>) + lit<")"> +
            assign<&ast::WithStmt::body>(ref<Statement>))> {};

  struct LabelledStatement
      : rule<create<ast::LabeledStmt>(
            assign<&ast::LabeledStmt::label>(ref<LabelIdentifier>) + lit<":"> +
            assign<&ast::LabeledStmt::body>(ref<Statement>))> {};

  struct CaseClause
      : rule<create<ast::SwitchCase>(
            kw<"case"> + assign<&ast::SwitchCase::test>(ref<Expression>) +
            lit<":"> +
            many(append<&ast::SwitchCase::consequent>(ref<Statement>)))> {};
  struct DefaultClause
      : rule<create<ast::SwitchCase>(
            kw<"default"> + lit<":"> +
            many(append<&ast::SwitchCase::consequent>(ref<Statement>)))> {};

  struct SwitchStatement
      : rule<create<ast::SwitchStmt>(
            kw<"switch"> + lit<"("> +
            assign<&ast::SwitchStmt::discriminant>(ref<Expression>) + lit<")"> +
            lit<"{"> + many(append<&ast::SwitchStmt::cases>(ref<CaseClause>)) +
            option(append<&ast::SwitchStmt::cases>(ref<DefaultClause>) +
                   many(append<&ast::SwitchStmt::cases>(ref<CaseClause>))) +
            lit<"}">)> {};

  struct CatchClause_
      : rule<create<ast::CatchClause>(
            kw<"catch"> +
            option(lit<"("> +
                   assign<&ast::CatchClause::param>(ref<Assignable>) +
                   lit<")">) +
            assign<&ast::CatchClause::body>(ref<BlockStmt_>))> {};

  struct TryStatement
      : rule<create<ast::TryStmt>(
            kw<"try"> + assign<&ast::TryStmt::block>(ref<BlockStmt_>) +
            ((assign<&ast::TryStmt::handler>(ref<CatchClause_>) +
              option(kw<"finally"> +
                     assign<&ast::TryStmt::finalizer>(ref<BlockStmt_>)))  //
             | (kw<"finally"> +
                assign<&ast::TryStmt::finalizer>(ref<BlockStmt_>))))> {};

  struct ExportDeclaration_
      : rule<ref<VariableStatement> | ref<ClassDeclaration> |
             ref<FunctionDeclaration>> {};

  struct ExportStatement
      : rule<create<ast::ExportStmt>(
            kw<"export"> +
            ((flag<&ast::ExportStmt::isDefault>(kw<"default">) +
              (assign<&ast::ExportStmt::declaration>(
                   ref<DefaultFunctionDeclaration> |
                   ref<DefaultClassDeclaration>)  //
               | (!DeclarationStart +
                  assign<&ast::ExportStmt::defaultExpr>(ref<AssignExpr>) +
                  Eos)))  //
             | (flag<&ast::ExportStmt::isNamespace>(lit<"*">) +
                option(kw<"as"> + append<&ast::ExportStmt::specifiers>(
                                      ref<ExportStarSpecifier>)) +
                kw<"from"> + assign<&ast::ExportStmt::source>(ref<STRING>) +
                ImportAttributes<&ast::ExportStmt::attributes> + Eos)  //
             | (ExportNamedList +
                option(kw<"from"> +
                       assign<&ast::ExportStmt::source>(ref<STRING>) +
                       ImportAttributes<&ast::ExportStmt::attributes>) +
                Eos)  //
             |
             assign<&ast::ExportStmt::declaration>(ref<ExportDeclaration_>)))> {
  };

  struct Statement
      : rule<ref<BlockStmt_> | ref<VariableStatement> | ref<ImportStatement> |
             ref<ExportStatement> | ref<EmptyStatement> |
             ref<ClassDeclaration> | ref<FunctionDeclaration> |
             ref<IfStatement> | ref<IterationStatement> |
             ref<ContinueStatement> | ref<BreakStatement> |
             ref<ReturnStatement> | ref<WithStatement> | ref<SwitchStatement> |
             ref<ThrowStatement> | ref<TryStatement> | ref<DebuggerStatement> |
             (!(lit<"{"> | DeclarationStart) +
              (ref<LabelledStatement> | ref<ExpressionStatement>))> {};

  struct Program_
      : rule<create<ast::Program>(
            option(gap::none + assign<&ast::Program::hashbang>(ref<HASHBANG>)) +
            many(ref<HTML_CLOSE_INITIAL>) +
            many(append<&ast::Program::body>(ref<Statement>)))> {};

  using entry = Program_;
  using ignored = WS;
  static constexpr auto word_boundary = IdContinue | cr<R"(\\)">;
  using hidden = list<SL_COMMENT, ML_COMMENT, HTML_COMMENT, HTML_CLOSE_LINE>;
};

template <bool Yield>
struct FunctionBody : JavaScriptSyntax<Yield>::BlockStmt_ {};
struct OrdinaryAssignment : JavaScriptSyntax<false>::AssignExpr {};
struct FormalParameter : JavaScriptSyntax<false>::ParamItem {};

struct JavaScript : JavaScriptSyntax<false> {};

}  // namespace javascript
