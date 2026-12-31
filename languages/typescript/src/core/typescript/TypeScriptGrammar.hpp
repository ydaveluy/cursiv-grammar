// The typescript language: its grammar.
#pragma once

#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "typescript/IdentifierValue.hpp"
#include "typescript/ast.hpp"

namespace typescript {

inline constexpr auto template_open_text = [](std::string_view text) {
  using Result = cursiv::ConversionResult<std::string_view>;
  if (text.empty() || text.front() != '`')
    return Result::err("A template opening fragment needs its backtick.");
  for (std::size_t i = 1; i < text.size(); ++i) {
    if (text[i] == '\\') {
      if (++i == text.size()) return Result::err("Incomplete template escape.");
    } else if (text[i] == '`' ||
               (text[i] == '$' && i + 1 < text.size() && text[i + 1] == '{')) {
      return Result::err(
          "A template opening fragment stops before its next delimiter.");
    }
  }
  return Result::ok(text.substr(1));
};

struct TypeScriptLexical : cursiv::GrammarSpec {
  // -- Trivia ----
  static constexpr auto LineTerminator = cr<R"(\r\n\u2028\u2029)">;
  static constexpr auto Bom = lit<"\uFEFF">;
  struct WS : terminal<Bom | some(cr<R"( \t\v\f\r\n\u2028\u2029)"> | uc::Zs)> {
  };
  struct SL_COMMENT : terminal<lit<"//"> + many(~LineTerminator)> {};
  struct ML_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};
  struct HTML_COMMENT : terminal<through(lit<"<!--">, lit<"-->">)> {};
  struct CDATA_COMMENT : terminal<through(lit<"<![CDATA[">, lit<"]]>">)> {};

  // A byte-order mark and a `#!` line open the text and nothing else.
  static constexpr auto Hashbang = lit<"#!"> + many(~LineTerminator);
  struct PROLOGUE : terminal<(Bom + option(Hashbang)) | Hashbang> {};

  static constexpr auto LineBreak =
      gap::has(eol | lit<"\xE2\x80\xA8"> | lit<"\xE2\x80\xA9">);

  // -- Identifiers ----
  static constexpr auto IdEscape =
      lit<"\\u"> + (repeat<4>(cr<"0-9a-fA-F">) |
                    (lit<"{"> + some(cr<"0-9a-fA-F">) + lit<"}">));
  static constexpr auto IdentifierStart = uc::L | uc::Nl | cr<"_$ᢅᢆ℘℮゛゜">;
  static constexpr auto IdentifierContinue = IdentifierStart | uc::Mn | uc::Mc |
                                             uc::Nd | uc::Pc |
                                             cr<"‌‍··፩-፱᧚・･">;
  static constexpr auto IdChars =
      (IdentifierStart | IdEscape) + many(IdentifierContinue | IdEscape);
  struct RawId : terminal<as<validate_identifier>(IdChars)> {};

  // Reserved unconditionally: every keyword minus the words a plain
  // identifier also admits.
  static constexpr auto StrictReservedButThis =
      kw<"break", "do", "instanceof", "typeof", "case", "else", "new", "var",
         "catch", "finally", "return", "void", "continue", "for", "switch",
         "while", "debugger", "function", "with", "default", "if", "throw",
         "delete", "in", "try", "class", "enum", "extends", "super", "const",
         "export", "import", "null", "true", "false">;
  static constexpr auto StrictReserved = StrictReservedButThis | kw<"this">;
  // Future-reserved and contextual words can be names in expressions.
  static constexpr auto ContextualKeywordWithoutYield =
      kw<"async", "as", "from", "of", "any", "number", "boolean", "string",
         "unique", "symbol", "never", "undefined", "object", "keyof", "type",
         "constructor", "namespace", "abstract", "module", "get", "set",
         "readonly", "is", "declare", "asserts", "infer", "satisfies", "global",
         "override", "accessor", "out", "using", "defer", "implements",
         "interface", "let", "package", "private", "protected", "public",
         "static", "await">;
  static constexpr auto ContextualKeyword =
      ContextualKeywordWithoutYield | kw<"yield">;
  static constexpr auto AllKeywords = StrictReserved | ContextualKeyword;

  struct PlainId : terminal<as<validate_identifier>(!AllKeywords + IdChars)> {};
  struct AnyName : rule<ref<RawId> | AllKeywords> {};
  struct ContextualName : rule<ref<RawId> | ContextualKeyword> {};
  struct IdentName : rule<ref<PlainId> | ContextualKeyword> {};
  struct GeneratorIdentName
      : rule<ref<PlainId> | ContextualKeywordWithoutYield> {};
  struct GeneratorIdent
      : rule<assign<&ast::Ident::name>(ref<GeneratorIdentName>)> {};
  struct NonYieldRawId
      : terminal<as<validate_identifier>(!kw<"yield"> + IdChars)> {};
  struct GeneratorBindingName : rule<ref<NonYieldRawId> | StrictReserved |
                                     ContextualKeywordWithoutYield> {};
  struct KeywordName : rule<AllKeywords> {};
  struct Ident : rule<assign<&ast::Ident::name>(ref<IdentName>)> {};
  // Any word, keywords included: `.foo` and `.#foo` both take one.
  struct PrivateOrName
      : terminal<as<validate_identifier>(option(lit<"#">) + IdChars)> {};
  struct PrivateId : terminal<as<validate_identifier>(lit<"#"> + IdChars)> {};
  struct PropertyName : rule<ref<PrivateOrName> | AllKeywords> {};
  struct MemberName : rule<assign<&ast::Ident::name>(ref<PropertyName>)> {};

  // A type name, a namespace name, or a `typeof` query, folded into one:
  // any word (keyword or not), joined by one or more dots.
  struct QualifiedName : rule<some((ref<RawId> | AllKeywords), lit<".">)> {};

  // The words that are a type of their own.
  static constexpr auto PredefinedName =
      kw<"any", "number", "boolean", "true", "false", "string", "symbol",
         "never", "undefined", "object", "void", "null">;
  // Dedicated type forms take precedence at the start of a type reference.
  struct TypeRefName
      : rule<(!(kw<"new", "unique"> | PredefinedName) +
              (ref<RawId> | StrictReservedButThis | ContextualKeyword) +
              many(lit<"."> + (ref<RawId> | AllKeywords))) |
             (PredefinedName + some(lit<"."> + (ref<RawId> | AllKeywords)))> {};

  // -- Literals ---- A digit separator stands only between two digits; a dot
  // or a radix prefix must be followed by an actual digit: an under-guarded
  // number out-munches a member access's leading '.'.
  static constexpr auto DecRest = many(option(lit<"_">) + d);
  static constexpr auto HexRest = many(option(lit<"_">) + cr<"0-9a-fA-F">);
  static constexpr auto OctRest = many(option(lit<"_">) + cr<"0-7">);
  static constexpr auto BinRest = many(option(lit<"_">) + cr<"01">);
  static constexpr auto DecInt = lit<"0"> | (cr<"1-9"> + DecRest);
  static constexpr auto Exponent = cr<"eE"> + option(cr<"+-">) + d + DecRest;

  static constexpr auto NumberBody =
      (DecInt + lit<"."> + option(d + DecRest) + option(Exponent)) |
      (lit<"."> + d + DecRest + option(Exponent)) |
      (DecInt + option(Exponent)) |
      (lit<"0"> + cr<"xX"> + cr<"0-9a-fA-F"> + HexRest) |
      (lit<"0"> + cr<"oO"> + cr<"0-7"> + OctRest) |
      (lit<"0"> + cr<"bB"> + cr<"01"> + BinRest) |
      // Legacy octal: accepted unconditionally.
      (lit<"0"> + some(cr<"0-7">));
  static constexpr auto BigIntBody =
      ((lit<"0"> + cr<"xX"> + cr<"0-9a-fA-F"> + HexRest) |
       (lit<"0"> + cr<"oO"> + cr<"0-7"> + OctRest) |
       (lit<"0"> + cr<"bB"> + cr<"01"> + BinRest) | DecInt) +
      lit<"n">;

  struct NUMBER : terminal<NumberBody> {};
  struct BIGINT : terminal<BigIntBody> {};
  // `-1` and `-1n` as literal types; read where a type is, never in an
  // expression, where `-` stays an operator.
  struct NEGATIVE_LITERAL : terminal<lit<"-"> + (BigIntBody | NumberBody)> {};

  static constexpr auto EscapeSeq = lit<"\\"> + (eol | any);
  struct STRING
      : terminal<(lit<"\""> + many(EscapeSeq | cr<R"(^"\\\r\n)">) + lit<"\"">) |
                 (lit<"'"> + many(EscapeSeq | cr<R"(^'\\\r\n)">) + lit<"'">)> {
  };

  struct ImportKey : rule<ref<AnyName> | ref<STRING>> {};

  static constexpr auto RegexBackslash = lit<"\\"> + cr<R"(^\r\n)">;
  static constexpr auto RegexClass =
      lit<"["> + many(RegexBackslash | cr<R"(^\r\n\\])">) + lit<"]">;
  struct REGEX_BODY
      : terminal<(RegexBackslash | RegexClass | cr<R"(^*\r\n\\/[)">)+many(
                     RegexBackslash | RegexClass | cr<R"(^\r\n\\/[)">) +
                 lit<"/"> + many(cr<"a-zA-Z">)> {};

  static constexpr auto TemplateChar =
      EscapeSeq | cr<R"(^`$\\)"> | lit<"$", !cr<"{">>;
  struct TplOpen
      : terminal<as<template_open_text>(lit<"`"> + many(TemplateChar))> {};
  struct TplText : terminal<some(TemplateChar)> {};
  struct TplQuasi : rule<option(ref<TplText>)> {};

  template <auto Quasis, auto Values, class ValueRule>
  static constexpr auto TemplateContents =
      append<Quasis>(ref<TplOpen>) +
      tight(many(skip(ignore<WS>,
                      hide<SL_COMMENT, ML_COMMENT, HTML_COMMENT, CDATA_COMMENT>,
                      lit<"${"> + append<Values>(ref<ValueRule>) + lit<"}">) +
                 append<Quasis>(ref<TplQuasi>)) +
            lit<"`">);

  // -- Keys shared by object/class/type/enum members ---- Any word is a key,
  // keywords included (`class: string;` inside an interface body, e.g.).
  struct PropKeyIdent
      : rule<assign<&ast::Ident::name>(ref<PlainId> | ref<PrivateId>)> {};
  struct NumberLit_ : rule<assign<&ast::NumberLit::text>(ref<NUMBER>)> {};
  struct BigIntLit_ : rule<assign<&ast::BigIntLit::text>(ref<BIGINT>)> {};
  struct StringLiteral : rule<assign<&ast::StringLit::text>(ref<STRING>)> {};
  struct KeywordAsKey : rule<assign<&ast::Ident::name>(ref<KeywordName>)> {};
  static constexpr auto PropKey = ref<PropKeyIdent> | ref<StringLiteral> |
                                  ref<NumberLit_> | ref<BigIntLit_> |
                                  ref<KeywordAsKey>;

  static constexpr auto AccessMod = kw<"public", "private", "protected">;

  // A statement ends on `;`, or at a line break, a `}` or the end of the text.
  static constexpr auto Eos = implied(lit<";">, LineBreak | &lit<"}"> | eof);

  // `declare` is a modifier only when its declaration starts on the same line.
  template <auto Ptr>
  static constexpr auto DeclareFor =
      option(flag<Ptr>(kw<"declare">) + !LineBreak);

  struct ThisExpr_ : rule<create<ast::ThisExpr>(kw<"this">)> {};
  struct SuperExpr_ : rule<create<ast::SuperExpr>(kw<"super">)> {};
  struct NullLit_ : rule<create<ast::NullLit>(kw<"null">)> {};
  struct BOOL_TOK : terminal<as<bool>(kw<"true", "false">)> {};
  struct BoolLit_ : rule<assign<&ast::BoolLit::value>(ref<BOOL_TOK>)> {};
  struct RegexLit_ : rule<assign<&ast::RegexLit::text>(lit<"/"> + gap::none +
                                                       ref<REGEX_BODY>)> {};

  struct MetaProperty_
      : rule<(assign<&ast::MetaProperty::meta>(kw<"new">) + lit<"."> +
              assign<&ast::MetaProperty::property>(kw<"target">))  //
             | (assign<&ast::MetaProperty::meta>(kw<"import">) + lit<"."> +
                assign<&ast::MetaProperty::property>(kw<"meta">))> {};

  struct EmptyStatement : rule<create<ast::EmptyStmt>(lit<";">)> {};

  struct DebuggerStatement
      : rule<create<ast::DebuggerStmt>(kw<"debugger"> + Eos)> {};

  struct ModuleExportName : rule<ref<AnyName> | ref<STRING>> {};

  struct ImportAttribute
      : rule<assign<&ast::ImportAttribute::key>(ref<ImportKey>) + lit<":"> +
             assign<&ast::ImportAttribute::value>(ref<STRING>)> {};

  template <auto Ptr>
  static constexpr auto ImportAttributesFor = option(
      kw<"with"> + lit<"{"> +
      many(append<Ptr>(ref<ImportAttribute>), lit<",">, trailing) + lit<"}">);

  struct ExportSpecifier
      : rule<option(flag<&ast::ExportSpecifier::isTypeOnly>(kw<"type">)) +
             assign<&ast::ExportSpecifier::local>(ref<ModuleExportName>) +
             option(kw<"as"> + assign<&ast::ExportSpecifier::exported>(
                                   ref<ModuleExportName>))> {};

  static constexpr auto ExportNamedList =
      lit<"{"> +
      many(append<&ast::ExportStmt::specifiers>(ref<ExportSpecifier>), lit<",">,
           trailing) +
      lit<"}">;

  struct ExportStarSpecifier
      : rule<assign<&ast::ExportSpecifier::exported>(ref<ModuleExportName>)> {};
};

// Named bridges keep the two context graphs and the shared ordinary type graph
// independent of C++ class-body/auto initialization order.
template <bool Generator>
struct TypeScriptContext;
template <bool Generator>
struct ContextParam;
template <bool Generator>
struct ContextExpression;
template <bool Generator>
struct ContextUnary;
template <bool Generator>
struct ContextStatement;
template <bool Generator>
struct ContextFunctionBody;
template <bool Generator>
struct ContextBlock;
template <bool Generator>
struct ContextAssign;
template <bool Generator>
struct ContextNoInAssign;
template <bool Generator>
struct ContextMethod;
struct SharedType;
struct SharedTypeAnnotation;
struct SharedTypeReference;
struct SharedTypeMember;
struct SharedTypeParam;

template <bool GeneratorContext>
struct TypeScriptContext : TypeScriptLexical {
  // -- Forward declarations ----
  struct ImportStatement;
  struct ImportEqualsStatement;
  struct NamespaceExportDeclaration;
  struct AssignExpr;
  struct BinaryExpr;
  struct UnaryExpr;
  struct NewExpr_;
  struct FunctionExpr_;
  struct ArrowFunctionExpr_;
  struct NoInAssignExpr;
  struct ClassExpr_;
  struct ArrayLiteral;
  struct ObjectLiteral;
  struct IdentPrimary;
  struct Assignable;
  struct TypeNoCond;
  struct TypeOrPredicate;
  struct PrimaryType;
  struct DecoratorExpr;
  struct ClassMember;
  struct TypeMember;
  struct AbstractDecl;
  struct VariableStatement;
  struct ExportStatement;

  // -- Params (shared by every parameter list the grammar has) ----
  struct TypeAnnotation : rule<lit<":"> + ref<TypeOrPredicate>> {};

  // Real TypeScript only ever accepts a parameter decorator on a class
  // constructor or method, which this port does not distinguish per
  // parameter list -- ported onto every parameter list alike instead
  // (over-acceptance, price nil).
  struct ParamItem
      : rule<(many(append<&ast::Param::decorators>(ref<DecoratorExpr>)) +
              flag<&ast::Param::rest>(lit<"...">) +
              assign<&ast::Param::pattern>(ref<Assignable>) +
              option(assign<&ast::Param::typeAnnotation>(
                  ref<SharedTypeAnnotation>)))  //
             | (many(append<&ast::Param::decorators>(ref<DecoratorExpr>)) +
                option(assign<&ast::Param::accessibility>(AccessMod)) +
                option(flag<&ast::Param::isOverride>(kw<"override">)) +
                option(flag<&ast::Param::isReadonly>(kw<"readonly">)) +
                assign<&ast::Param::pattern>(ref<Assignable>) +
                option(flag<&ast::Param::optional>(lit<"?">)) +
                option(assign<&ast::Param::typeAnnotation>(
                    ref<SharedTypeAnnotation>)) +
                option(lit<"="> + assign<&ast::Param::defaultValue>(
                                      ref<ContextAssign<GeneratorContext>>)))> {
  };

  template <auto Ptr, bool Generator = GeneratorContext>
  static constexpr auto ParamTailFor =
      many(append<Ptr>(ref<ContextParam<Generator>>), lit<",">, trailing) +
      lit<")">;
  template <auto Ptr, bool Generator = GeneratorContext>
  static constexpr auto ParamListFor = lit<"("> + ParamTailFor<Ptr, Generator>;

  template <auto Ptr>
  static constexpr auto TypeParamsClauseFor = option(
      lit<"<"> + many(append<Ptr>(ref<SharedTypeParam>), lit<",">, trailing) +
      lit<">">);
  template <auto Ptr>
  static constexpr auto TypeArgsFor =
      lit<"<"> + many(append<Ptr>(ref<SharedType>), lit<",">);
  template <auto Ptr>
  static constexpr auto TypeArgsClauseFor = TypeArgsFor<Ptr> + lit<">">;
  // In an expression, `>=` and `>>` are operators.
  template <auto Ptr>
  static constexpr auto ExprTypeArgsFor =
      TypeArgsFor<Ptr> + lit<">", !cr<">=">>;

  // -- Types ----
  struct TypeParam
      : rule<many(append<&ast::TypeParam::modifiers>(
                      as<ast::Modifier::isConst>(kw<"const">)) |
                  append<&ast::TypeParam::modifiers>(
                      as<ast::Modifier::isIn>(kw<"in">)) |
                  append<&ast::TypeParam::modifiers>(
                      as<ast::Modifier::isOut>(kw<"out">))) +
             assign<&ast::TypeParam::name>(ref<ContextualName>) +
             option(kw<"extends"> +
                    assign<&ast::TypeParam::constraint>(ref<SharedType>)) +
             option(lit<"="> +
                    assign<&ast::TypeParam::defaultType>(ref<SharedType>))> {};

  struct PredefinedType
      : rule<(flag<&ast::PredefinedType::unique>(kw<"unique">) +
              assign<&ast::PredefinedType::name>(kw<"symbol">)) |
             assign<&ast::PredefinedType::name>(
                 PredefinedName | ref<NUMBER> | ref<BIGINT> |
                 ref<NEGATIVE_LITERAL> | ref<STRING>)> {};

  struct TypeReference
      : rule<(assign<&ast::TypeRef::name>(ref<TypeRefName>) +
              option(TypeArgsClauseFor<&ast::TypeRef::typeArgs>)) |
             (assign<&ast::TypeRef::name>(PredefinedName) +
              TypeArgsClauseFor<&ast::TypeRef::typeArgs>)> {};

  // Heritage clauses and predicates name a type, `object` like any other.
  struct PredefinedReference
      : rule<assign<&ast::TypeRef::name>(PredefinedName)> {};
  static constexpr auto NameReference =
      ref<SharedTypeReference> | ref<PredefinedReference>;

  struct TypeQuery
      : rule<kw<"typeof"> + assign<&ast::TypeQuery::name>(ref<QualifiedName>) +
             option(TypeArgsClauseFor<&ast::TypeQuery::typeArgs>)> {};

  static constexpr auto TypeMemberEnd = lit<";"> | lit<",">;
  template <auto Ptr>
  static constexpr auto TypeMembers =
      many(append<Ptr>(ref<SharedTypeMember>) + option(TypeMemberEnd));

  struct ObjectType
      : rule<create<ast::ObjectType>(
            lit<"{"> + TypeMembers<&ast::ObjectType::members> + lit<"}">)> {};

  struct SignedReadonly : rule<(lit<"+"> | lit<"-">)+kw<"readonly">> {};
  struct SignedOptional : rule<(lit<"+"> | lit<"-">)+lit<"?">> {};

  struct MappedType
      : rule<lit<"{"> +
             option(assign<&ast::MappedType::readonlyMod>(
                 kw<"readonly"> | ref<SignedReadonly>)) +
             lit<"["> + assign<&ast::MappedType::name>(ref<ContextualName>) +
             kw<"in"> + assign<&ast::MappedType::constraint>(ref<SharedType>) +
             option(kw<"as"> +
                    assign<&ast::MappedType::nameType>(ref<SharedType>)) +
             lit<"]"> +
             option(assign<&ast::MappedType::optionalMod>(
                 lit<"?"> | ref<SignedOptional>)) +
             option(assign<&ast::MappedType::type>(ref<SharedTypeAnnotation>)) +
             option(TypeMemberEnd) + lit<"}">> {};

  static constexpr auto IndexedTypeTail = nest<&ast::IndexedType::object>(
      !LineBreak + lit<"["> +
      option(assign<&ast::IndexedType::index>(ref<SharedType>)) + lit<"]">);

  struct ThisType : rule<create<ast::ThisType>(kw<"this">)> {};

  struct NamedTupleMember
      : rule<option(flag<&ast::NamedTupleMember::rest>(lit<"...">)) +
             assign<&ast::NamedTupleMember::name>(ref<AnyName>) +
             option(flag<&ast::NamedTupleMember::optional>(lit<"?">)) +
             lit<":"> + assign<&ast::NamedTupleMember::type>(ref<SharedType>)> {
  };
  struct RestType
      : rule<lit<"..."> + assign<&ast::RestType::type>(ref<SharedType>)> {};
  struct OptionalType
      : rule<assign<&ast::OptionalType::type>(ref<SharedType>) + lit<"?">> {};
  struct TupleElement : rule<ref<NamedTupleMember> | ref<RestType> |
                             ref<OptionalType> | ref<SharedType>> {};

  struct TemplateType
      : rule<create<ast::TemplateLiteralType>(
            TemplateContents<&ast::TemplateLiteralType::quasis,
                             &ast::TemplateLiteralType::types, SharedType>)> {};

  struct InferTypeParam
      : rule<assign<&ast::TypeParam::name>(ref<ContextualName>) +
             option(kw<"extends"> +
                    assign<&ast::TypeParam::constraint>(ref<TypeNoCond>))> {};
  struct InferType : rule<kw<"infer"> + assign<&ast::InferType::typeParam>(
                                            ref<InferTypeParam>)> {};

  struct ImportType
      : rule<option(flag<&ast::ImportType::isTypeOf>(kw<"typeof">)) +
             kw<"import"> + lit<"("> +
             assign<&ast::ImportType::argument>(ref<SharedType>) +
             option(lit<","> + option(assign<&ast::ImportType::options>(
                                          ref<ObjectLiteral>) +
                                      option(lit<",">))) +
             lit<")"> +
             option(lit<"."> +
                    assign<&ast::ImportType::qualifier>(ref<QualifiedName>)) +
             option(TypeArgsClauseFor<&ast::ImportType::typeArgs>)> {};

  struct PrimaryTypeBase
      : rule<ref<PredefinedType>  //
             | ref<ImportType>    //
             | ref<TypeQuery>     //
             | ref<TemplateType>  //
             | ref<InferType>     //
             | ref<ThisType>      //
             | (kw<"keyof"> +
                assign<&ast::KeyOfType::operand>(ref<PrimaryType>))  //
             | (kw<"readonly"> +
                assign<&ast::ReadonlyType::operand>(ref<PrimaryType>))  //
             | (lit<"["> +
                many(append<&ast::TupleType::elements>(ref<TupleElement>),
                     lit<",">, trailing) +
                lit<"]">)                //
             | ref<MappedType>           //
             | ref<ObjectType>           //
             | ref<SharedTypeReference>  //
             | (lit<"("> + ref<SharedType> + lit<")">)> {};

  struct PrimaryType : rule<ref<PrimaryTypeBase> + many(IndexedTypeTail)> {};

  struct TypeBinExpr : infix<PrimaryType, ast::TypeBinExpr,
                             levels(left(lit<"&">), left(lit<"|">))> {};

  struct FunctionType
      : rule<TypeParamsClauseFor<&ast::FunctionType::typeParams> +
             ParamListFor<&ast::FunctionType::params> + lit<"=>"> +
             assign<&ast::FunctionType::returnType>(ref<TypeOrPredicate>)> {};

  struct ConstructorType
      : rule<option(flag<&ast::ConstructorType::isAbstract>(kw<"abstract">)) +
             kw<"new"> +
             TypeParamsClauseFor<&ast::ConstructorType::typeParams> +
             ParamListFor<&ast::ConstructorType::params> + lit<"=>"> +
             assign<&ast::ConstructorType::returnType>(ref<SharedType>)> {};

  // The extends type of a conditional and the constraint of an `infer` hold
  // no conditional type of their own.
  struct TypeNoCond : rule<(option(lit<"|"> | lit<"&">) + ref<TypeBinExpr>)  //
                           | ref<FunctionType>                               //
                           | ref<ConstructorType>> {};

  struct Type_
      : rule<ref<TypeNoCond> +
             option(nest<&ast::ConditionalType::checkType>(
                 !LineBreak + kw<"extends"> +
                 assign<&ast::ConditionalType::extendsType>(ref<TypeNoCond>) +
                 lit<"?"> +
                 assign<&ast::ConditionalType::trueType>(ref<SharedType>) +
                 lit<":"> +
                 assign<&ast::ConditionalType::falseType>(ref<SharedType>)))> {
  };

  // `x is T` and `this is T` take a whole type; `asserts x` may have none.
  struct TypePredicate
      : rule<(assign<&ast::TypePredicateType::param>(ref<ThisType> |
                                                     NameReference) +
              !LineBreak + kw<"is"> +
              assign<&ast::TypePredicateType::type>(ref<SharedType>))  //
             |
             (flag<&ast::TypePredicateType::asserts>(kw<"asserts">) +
              !LineBreak +
              assign<&ast::TypePredicateType::param>(ref<ThisType> |
                                                     NameReference) +
              option(!LineBreak + kw<"is"> +
                     assign<&ast::TypePredicateType::type>(ref<SharedType>)))> {
  };
  struct TypeOrPredicate : rule<ref<SharedType> | ref<TypePredicate>> {};

  // No binary operator in a computed key: `[K in T]` is a mapped type.
  static constexpr auto TypeMemberPropName =
      (flag<&ast::TypeMember::computed>(lit<"[">) +
       assign<&ast::TypeMember::key>(ref<ContextUnary<GeneratorContext>>) +
       lit<"]">)  //
      | assign<&ast::TypeMember::key>(PropKey);

  struct CallSignature
      : rule<TypeParamsClauseFor<&ast::TypeMember::typeParams> +
             flag<&ast::TypeMember::isCall>(lit<"(">) +
             ParamTailFor<&ast::TypeMember::params> +
             option(
                 assign<&ast::TypeMember::type>(ref<SharedTypeAnnotation>))> {};

  struct TypeMember
      : rule<(  // index signature
                 option(flag<&ast::TypeMember::readonly_>(kw<"readonly">)) +
                 flag<&ast::TypeMember::isIndex>(lit<"[">) +
                 assign<&ast::TypeMember::indexName>(ref<ContextualName>) +
                 lit<":"> +
                 assign<&ast::TypeMember::indexKeyType>(ref<SharedType>) +
                 lit<"]"> +
                 assign<&ast::TypeMember::type>(ref<SharedTypeAnnotation>))  //
             | (  // construct signature
                   flag<&ast::TypeMember::isConstruct>(kw<"new">) +
                   TypeParamsClauseFor<&ast::TypeMember::typeParams> +
                   ParamListFor<&ast::TypeMember::params> +
                   option(assign<&ast::TypeMember::type>(
                       ref<SharedTypeAnnotation>)))  //
             | ref<CallSignature>                    //
             | (                                     // getter signature
                   flag<&ast::TypeMember::isGetter>(kw<"get">) +
                   TypeMemberPropName + lit<"("> + lit<")"> +
                   option(assign<&ast::TypeMember::type>(
                       ref<SharedTypeAnnotation>)))  //
             | (                                     // setter signature
                   flag<&ast::TypeMember::isSetter>(kw<"set">) +
                   TypeMemberPropName + lit<"("> +
                   ParamTailFor<&ast::TypeMember::params>)  //
             | (  // method or property signature
                   option(flag<&ast::TypeMember::readonly_>(kw<"readonly">)) +
                   TypeMemberPropName +
                   option(flag<&ast::TypeMember::optional>(lit<"?">)) +
                   ((TypeParamsClauseFor<&ast::TypeMember::typeParams> +
                     flag<&ast::TypeMember::isMethod>(lit<"(">) +
                     ParamTailFor<&ast::TypeMember::params> +
                     option(assign<&ast::TypeMember::type>(
                                ref<SharedTypeAnnotation>)  //
                            | (lit<"=>"> + assign<&ast::TypeMember::type>(
                                               ref<SharedType>))))  //
                    | option(assign<&ast::TypeMember::type>(
                          ref<SharedTypeAnnotation>))))> {};

  // -- Templates (tag stays null for the untagged use in PrimaryExpr) ----
  static constexpr auto TemplateBody =
      TemplateContents<&ast::TemplateLit::quasis,
                       &ast::TemplateLit::expressions,
                       ContextExpression<GeneratorContext>>;
  struct TemplateLiteral : rule<create<ast::TemplateLit>(TemplateBody)> {};

  // -- Primary expressions ----
  struct Literal : rule<ref<NullLit_> | ref<BoolLit_> | ref<StringLiteral> |
                        ref<TemplateLiteral> | ref<RegexLit_> |
                        ref<BigIntLit_> | ref<NumberLit_>> {};

  struct ParenExpr
      : rule<lit<"("> + ref<ContextExpression<GeneratorContext>> + lit<")">> {};

  template <class Operand>
  struct YieldExpr_
      : rule<kw<"yield"> +
             option(!LineBreak +
                    option(flag<&ast::YieldExpr::delegate>(lit<"*">)) +
                    assign<&ast::YieldExpr::argument>(ref<Operand>))> {};

  // Outside a generator the native parser recognizes only this same-line
  // identifier/keyword/number/bigint/string lookahead. Templates remain tags.
  static constexpr auto YieldStart = [] {
    if constexpr (GeneratorContext)
      return &kw<"yield">;
    else
      return &(kw<"yield"> + !LineBreak +
               (ref<RawId> | ref<NUMBER> | ref<BIGINT> | ref<STRING>));
  }();

  // A cast takes a unary expression. Arrows live at assignment level, so
  // `<T>(x) => y` is a generic arrow rather than a cast of an arrow.
  struct TypeAssertionExpr_
      : rule<TypeArgsClauseFor<&ast::TypeAssertionExpr::typeArgs> +
             assign<&ast::TypeAssertionExpr::expression>(
                 ref<ContextUnary<GeneratorContext>>)> {};

  struct ImportCallExpr_
      : rule<kw<"import"> + lit<"("> +
             assign<&ast::ImportCallExpr::source>(
                 ref<ContextAssign<GeneratorContext>>) +
             option(lit<","> +
                    option(assign<&ast::ImportCallExpr::options>(
                               ref<ContextAssign<GeneratorContext>>) +
                           option(lit<",">))) +
             lit<")">> {};

  struct PrimaryExpr
      : rule<ref<ThisExpr_> | ref<SuperExpr_> | ref<MetaProperty_> |
             ref<ImportCallExpr_> | ref<Literal> | ref<ArrayLiteral> |
             ref<ObjectLiteral> | ref<ParenExpr> | ref<FunctionExpr_> |
             ref<ClassExpr_> | ref<TypeAssertionExpr_> | ref<IdentPrimary>> {};

  // -- Member / call / new chain ----
  static constexpr auto Spread = lit<"...">;
  struct SpreadArg : rule<Spread + assign<&ast::Spread::argument>(
                                       ref<ContextAssign<GeneratorContext>>)> {
  };
  static constexpr auto OneArg =
      ref<SpreadArg> | ref<ContextAssign<GeneratorContext>>;

  // `?.` is not an optional-chain punctuator before a decimal digit.
  static constexpr auto OptionalChain = lit<"?.", !d>;
  static constexpr auto MemberTail =
      nest<&ast::MemberExpr::object>(
          option(flag<&ast::MemberExpr::optional>(OptionalChain)) +
          flag<&ast::MemberExpr::computed>(lit<"[">) +
          assign<&ast::MemberExpr::property>(
              ref<ContextExpression<GeneratorContext>>) +
          lit<"]">) |
      nest<&ast::MemberExpr::object>(
          (flag<&ast::MemberExpr::optional>(OptionalChain) |
           lit<".">)+assign<&ast::MemberExpr::property>(ref<MemberName>));

  static constexpr auto CallArguments =
      lit<"("> +
      many(append<&ast::CallExpr::args>(OneArg), lit<",">, trailing) + lit<")">;
  static constexpr auto NewArguments =
      lit<"("> + many(append<&ast::NewExpr::args>(OneArg), lit<",">, trailing) +
      lit<")">;

  struct MemberOnlyExpr : rule<(ref<PrimaryExpr> | ref<NewExpr_>)+many(
                              !OptionalChain + MemberTail)> {};

  struct NewExpr_
      : rule<kw<"new"> + assign<&ast::NewExpr::callee>(ref<MemberOnlyExpr>) +
             option(ExprTypeArgsFor<&ast::NewExpr::typeArgs>) +
             (NewArguments | !(lit<"("> | OptionalChain))> {};

  static constexpr auto NonNullTail =
      nest<&ast::NonNullExpr::operand>(!LineBreak + lit<"!", !cr<"=">>);

  static constexpr auto PostfixTail =
      MemberTail |
      nest<&ast::InstantiationExpr::expression>(
          ExprTypeArgsFor<&ast::InstantiationExpr::typeArgs> +
          !(lit<"("> | lit<"+"> | lit<"-">)) |
      nest<&ast::CallExpr::callee>(
          option(flag<&ast::CallExpr::optional>(OptionalChain)) +
          option(ExprTypeArgsFor<&ast::CallExpr::typeArgs>) + CallArguments) |
      nest<&ast::TemplateLit::tag>(TemplateBody) |
      // No line break before a postfix operator: `a \n ++b` is two statements.
      nest<&ast::PostfixUpdateExpr::operand>(
          !LineBreak +
          assign<&ast::PostfixUpdateExpr::op>(lit<"++"> | lit<"--">)) |
      NonNullTail;

  // A `(` always goes on with a call, even across a line break.
  struct PostfixExpr
      : rule<(ref<PrimaryExpr> | ref<NewExpr_>)+many(PostfixTail) + !lit<"(">> {
  };

  static constexpr auto ContextIdent = [] {
    if constexpr (GeneratorContext)
      return ref<GeneratorIdent>;
    else
      return ref<Ident>;
  }();
  struct IdentPrimary
      : rule<ContextIdent
             | create<ast::Ident>(assign<&ast::Ident::name>(ref<PrivateId>))> {
  };

  // -- Unary chain ----
  template <class Recursive, class Chain>
  static constexpr auto UnaryBody =
      create<ast::UnaryExpr>(
          assign<&ast::UnaryExpr::op>(kw<"delete", "void", "typeof">) +
          assign<&ast::UnaryExpr::operand>(ref<Recursive>)) |
      create<ast::PrefixUpdateExpr>(
          assign<&ast::PrefixUpdateExpr::op>(lit<"++"> | lit<"--">) +
          assign<&ast::PrefixUpdateExpr::operand>(ref<Recursive>)) |
      create<ast::UnaryExpr>(assign<&ast::UnaryExpr::op>(
                                 lit<"+", !cr<"+=">> | lit<"-", !cr<"-=">> |
                                 lit<"~"> | lit<"!", !cr<"=">>) +
                             assign<&ast::UnaryExpr::operand>(ref<Recursive>)) |
      create<ast::AwaitExpr>(kw<"await"> +
                             assign<&ast::AwaitExpr::operand>(ref<Recursive>)) |
      ref<Chain>;
  struct UnaryExpr : rule<UnaryBody<UnaryExpr, PostfixExpr>> {};

  static constexpr auto PowerOp = lit<"**", !cr<"=">>;
  static constexpr auto MultiplicativeOp =
      lit<"*", !cr<"*=">> | lit<"/", !cr<"=">> | lit<"%", !cr<"=">>;
  static constexpr auto AdditiveOp = lit<"+", !cr<"+=">> | lit<"-", !cr<"-=">>;

  struct PowerExpr : infix<UnaryExpr, ast::BinaryExpr, right(PowerOp)> {};
  struct MultiplyExpr
      : infix<PowerExpr, ast::BinaryExpr, left(MultiplicativeOp)> {};
  struct AddExpr : infix<MultiplyExpr, ast::BinaryExpr, left(AdditiveOp)> {};
  static constexpr auto ShiftOp =
      lit<"<<", !cr<"=">> |
      (lit<">"> + gap::none + lit<">"> + gap::none + lit<">", !cr<"=">>) |
      (lit<">"> + gap::none + lit<">", !cr<"=>">>);

  // One table for `**` to `<<`; Power, Multiply and Add stay for AssertionTail.
  struct ShiftExpr : infix<UnaryExpr, ast::BinaryExpr,
                           levels(right(PowerOp), left(MultiplicativeOp),
                                  left(AdditiveOp), left(ShiftOp))> {};

  template <class Power, class Multiply, class Add>
  static constexpr auto AssertionTailFor =
      option(nest<&ast::BinaryExpr::left>(
          assign<&ast::BinaryExpr::op>(PowerOp) +
          assign<&ast::BinaryExpr::right>(ref<Power>))) +
      many(nest<&ast::BinaryExpr::left>(
          assign<&ast::BinaryExpr::op>(MultiplicativeOp) +
          assign<&ast::BinaryExpr::right>(ref<Power>))) +
      many(nest<&ast::BinaryExpr::left>(
          assign<&ast::BinaryExpr::op>(AdditiveOp) +
          assign<&ast::BinaryExpr::right>(ref<Multiply>))) +
      many(nest<&ast::BinaryExpr::left>(
          assign<&ast::BinaryExpr::op>(ShiftOp) +
          assign<&ast::BinaryExpr::right>(ref<Add>)));

  static constexpr auto AssertionTail =
      AssertionTailFor<PowerExpr, MultiplyExpr, AddExpr>;
  static constexpr auto RelationalOpNoIn =
      lit<"<="> | lit<">="> | lit<"<", !cr<"=<">> | lit<">", !cr<"=>">> |
      kw<"instanceof">;

  struct RelationalExpr
      : rule<(create<ast::AsExpr>(
                  assign<&ast::AsExpr::expression>(ref<RelationalExpr>) +
                  !LineBreak + kw<"as"> +
                  assign<&ast::AsExpr::target>(ref<SharedType>)) +
              AssertionTail) |
             (create<ast::SatisfiesExpr>(
                  assign<&ast::SatisfiesExpr::expression>(ref<RelationalExpr>) +
                  !LineBreak + kw<"satisfies"> +
                  assign<&ast::SatisfiesExpr::target>(ref<SharedType>)) +
              AssertionTail) |
             (assign<&ast::BinaryExpr::left>(ref<RelationalExpr>) +
              assign<&ast::BinaryExpr::op>(RelationalOpNoIn | kw<"in">) +
              assign<&ast::BinaryExpr::right>(ref<ShiftExpr>)) |
             ref<ShiftExpr>> {};

  static constexpr auto BinaryLevels = levels(
      left(lit<"==="> | lit<"!=="> | lit<"==", !cr<"=">> | lit<"!=", !cr<"=">>),
      left(lit<"&", !cr<"&=">>),  //
      left(lit<"^", !cr<"=">>),   //
      left(lit<"|", !cr<"|=">>),  //
      left(lit<"&&", !cr<"=">>),  //
      left(lit<"||", !cr<"=">>),  //
      left(lit<"??", !cr<"=">>));
  struct BinaryExpr : infix<RelationalExpr, ast::BinaryExpr, BinaryLevels> {};

  struct ConditionalExpr
      : rule<(assign<&ast::ConditionalExpr::test>(ref<BinaryExpr>) +
              lit<"?", !cr<"?"> + !(lit<"."> + !d)> +
              assign<&ast::ConditionalExpr::consequent>(
                  ref<ContextAssign<GeneratorContext>>) +
              lit<":"> +
              assign<&ast::ConditionalExpr::alternate>(
                  ref<ContextAssign<GeneratorContext>>))  //
             | ref<BinaryExpr>> {};

  static constexpr auto AssignmentOp =
      lit<"=", !cr<"=>">> | lit<"*="> | lit<"/="> | lit<"%="> | lit<"+="> |
      lit<"-="> | lit<"<<="> | lit<">>>="> | lit<">>="> | lit<"&="> |
      lit<"^="> | lit<"|="> | lit<"**="> |
      lit<"?"
          "?="> |
      lit<"&&="> | lit<"||=">;
  struct AssignmentOperator : rule<AssignmentOp> {};
  template <class Binary, class Conditional, class Recursive, class Arrow>
  static constexpr auto AssignmentBody = [] {
    constexpr auto ordinary =
        create<ast::AssignExpr>(
            assign<&ast::AssignExpr::target>(ref<Binary>) +
            assign<&ast::AssignExpr::op>(ref<AssignmentOperator>) +
            assign<&ast::AssignExpr::value>(ref<Recursive>)) |
        ref<Conditional>;
    // Native5.9.3 dispatches Yield, then Arrow, then conditional/assignment.
    // The generator identifier and single-parameter paths exclude yield.
    if constexpr (GeneratorContext)
      return ref<YieldExpr_<Recursive>> | ref<Arrow> | ordinary;
    else
      return (YieldStart + ref<YieldExpr_<Recursive>>) |
             (!YieldStart + (ref<Arrow> | ordinary));
  }();
  struct AssignExpr : rule<AssignmentBody<BinaryExpr, ConditionalExpr,
                                          AssignExpr, ArrowFunctionExpr_>> {};

  struct Expression : infix<AssignExpr, ast::BinaryExpr, left(lit<",">)> {};

  // -- Functions ----
  template <bool Generator, auto Types, auto Params, auto Return>
  static constexpr auto FunctionSignatureFor =
      TypeParamsClauseFor<Types> + ParamListFor<Params, Generator> +
      option(assign<Return>(ref<SharedTypeAnnotation>));

  template <bool Generator>
  static constexpr auto FunctionExpressionTail =
      option(assign<&ast::FunctionExpr::name>(ref<RawId>)) +
      FunctionSignatureFor<Generator, &ast::FunctionExpr::typeParams,
                           &ast::FunctionExpr::params,
                           &ast::FunctionExpr::returnType> +
      assign<&ast::FunctionExpr::body>(ref<ContextFunctionBody<Generator>>);
  struct FunctionExpr_
      : rule<option(flag<&ast::FunctionExpr::isAsync>(kw<"async">) +
                    !LineBreak) +
             kw<"function"> +
             ((flag<&ast::FunctionExpr::isGenerator>(lit<"*">) +
               FunctionExpressionTail<true>) |
              FunctionExpressionTail<false>)> {};

  struct ArrowSingleParam : rule<assign<&ast::Param::pattern>(ContextIdent)> {};

  static constexpr auto ArrowParams =
      ParamListFor<&ast::ArrowFunctionExpr::params, false> |
      append<&ast::ArrowFunctionExpr::params>(ref<ArrowSingleParam>);

  static constexpr auto ArrowSignature = [] {
    constexpr auto signature =
        TypeParamsClauseFor<&ast::ArrowFunctionExpr::typeParams> + ArrowParams;
    // Parenthesis lookahead runs in the outer Yield context, before params
    // reset it. A generic arrow starts with < and follows its own lookahead.
    if constexpr (GeneratorContext)
      return !(lit<"("> + kw<"yield">)+signature;
    else
      return signature;
  }();

  template <class ExpressionBody>
  static constexpr auto ArrowFunctionBody = create<ast::ArrowFunctionExpr>(
      option(flag<&ast::ArrowFunctionExpr::isAsync>(kw<"async">) + !LineBreak) +
      ArrowSignature +
      option(assign<&ast::ArrowFunctionExpr::returnType>(
          ref<SharedTypeAnnotation>)) +
      !LineBreak + lit<"=>"> +
      // A `{` always opens a block.
      (assign<&ast::ArrowFunctionExpr::block>(ref<ContextFunctionBody<false>>) |
       (!lit<"{"> +
        assign<&ast::ArrowFunctionExpr::exprBody>(ref<ExpressionBody>))));
  struct ArrowFunctionExpr_ : rule<ArrowFunctionBody<ContextAssign<false>>> {};

  // -- Array / object literals ----
  struct ArrayElementBeforeComma
      : rule<(OneArg | create<ast::Elision>)+lit<",">> {};
  struct ArrayLiteral
      : rule<lit<"["> +
             many(append<&ast::ArrayLit::elements>(
                 ref<ArrayElementBeforeComma>)) +
             option(append<&ast::ArrayLit::elements>(OneArg)) + lit<"]">> {};

  static constexpr auto PropName =
      (flag<&ast::Prop::computed>(lit<"[">) +
       assign<&ast::Prop::key>(ref<ContextAssign<GeneratorContext>>) +
       lit<"]">)  //
      | assign<&ast::Prop::key>(PropKey);

  struct MethodBody : rule<ParamListFor<&ast::FunctionExpr::params, false> +
                           option(assign<&ast::FunctionExpr::returnType>(
                               ref<SharedTypeAnnotation>)) +
                           assign<&ast::FunctionExpr::body>(
                               ref<ContextFunctionBody<false>>)> {};
  struct GenericMethodBody
      : rule<FunctionSignatureFor<
                 GeneratorContext, &ast::FunctionExpr::typeParams,
                 &ast::FunctionExpr::params, &ast::FunctionExpr::returnType> +
             assign<&ast::FunctionExpr::body>(
                 ref<ContextFunctionBody<GeneratorContext>>)> {};

  template <bool Generator>
  static constexpr auto ObjectMethodTail =
      PropName + flag<&ast::Prop::isMethod>(
                     assign<&ast::Prop::value>(ref<ContextMethod<Generator>>));
  struct Property
      : rule<(PropName + lit<":"> +
              assign<&ast::Prop::value>(ref<ContextAssign<GeneratorContext>>)) |
             (option(flag<&ast::Prop::isAsync>(kw<"async"> + !LineBreak)) +
              ((flag<&ast::Prop::isGenerator>(lit<"*">) +
                ObjectMethodTail<true>) |
               ObjectMethodTail<false>)) |
             (flag<&ast::Prop::isGetter>(kw<"get">) + PropName +
              assign<&ast::Prop::value>(ref<MethodBody>)) |
             (flag<&ast::Prop::isSetter>(kw<"set">) + PropName +
              assign<&ast::Prop::value>(ref<MethodBody>)) |
             // `...x`, or a name on its own; in a pattern, `!` and a default.
             assign<&ast::Prop::value>(
                 ref<SpreadArg> |
                 ref<Ident> + option(NonNullTail) +
                     option(nest<&ast::AssignExpr::target>(
                         assign<&ast::AssignExpr::op>(lit<"=", !cr<"=>">>) +
                         assign<&ast::AssignExpr::value>(
                             ref<ContextAssign<GeneratorContext>>))))> {};

  struct ObjectLiteral
      : rule<lit<"{"> +
             many(append<&ast::ObjectLit::properties>(ref<Property>), lit<",">,
                  trailing) +
             lit<"}">> {};

  // -- Decorators ---- A decorator's own expression chain is narrower than
  // a general one; reused here through the general member/call machinery,
  // which is strictly not narrower.
  static constexpr auto DecoratorMemberTail = nest<&ast::MemberExpr::object>(
      lit<"."> + assign<&ast::MemberExpr::property>(ref<MemberName>));
  static constexpr auto DecoratorCallTail =
      nest<&ast::CallExpr::callee>(CallArguments);

  struct DecoratorExpr
      : rule<lit<"@"> +
             (ref<Ident> |
              (lit<"("> + ref<ContextExpression<GeneratorContext>> +
               lit<")">)) +
             many(DecoratorMemberTail | DecoratorCallTail)> {};

  // -- Classes ----
  struct ClassMemberKeyIdent
      : rule<assign<&ast::Ident::name>(ref<PrivateOrName>)> {};
  static constexpr auto ClassMemberKey =
      (flag<&ast::ClassMember::computed>(lit<"[">) +
       assign<&ast::ClassMember::key>(ref<ContextAssign<GeneratorContext>>) +
       lit<"]">)  //
      | assign<&ast::ClassMember::key>(ref<ClassMemberKeyIdent> |
                                       ref<StringLiteral> | ref<NumberLit_> |
                                       ref<BigIntLit_> | ref<KeywordAsKey>);

  // The modifiers in any order, an accessibility word among them.
  static constexpr auto ClassModifier =
      append<&ast::ClassMember::modifiers>(
          as<ast::Modifier::isDeclare>(kw<"declare">)) |
      append<&ast::ClassMember::modifiers>(
          as<ast::Modifier::isStatic>(kw<"static"> + !lit<"{">)) |
      append<&ast::ClassMember::modifiers>(
          as<ast::Modifier::isOverride>(kw<"override">)) |
      append<&ast::ClassMember::modifiers>(
          as<ast::Modifier::isAccessor>(kw<"accessor">));

  static constexpr auto MemberBase =
      many(append<&ast::ClassMember::decorators>(ref<DecoratorExpr>)) +
      option((assign<&ast::ClassMember::accessibility>(AccessMod) +
              many(ClassModifier))  //
             | (some(ClassModifier) +
                option(assign<&ast::ClassMember::accessibility>(AccessMod) +
                       many(ClassModifier)))) +
      option(flag<&ast::ClassMember::isAsync>(kw<"async"> + !LineBreak)) +
      option(flag<&ast::ClassMember::isReadonly>(kw<"readonly">));

  template <bool Generator>
  static constexpr auto ClassMethodTail =
      ClassMemberKey + option(flag<&ast::ClassMember::optional>(lit<"?">)) +
      TypeParamsClauseFor<&ast::ClassMember::typeParams> +
      flag<&ast::ClassMember::isMethod>(lit<"(">) +
      ParamTailFor<&ast::ClassMember::params, Generator> +
      option(assign<&ast::ClassMember::returnType>(ref<SharedTypeAnnotation>)) +
      option(
          assign<&ast::ClassMember::body>(ref<ContextFunctionBody<Generator>>));

  struct ClassMember
      : rule<(  // static initialisation block
                 many(append<&ast::ClassMember::decorators>(
                     ref<DecoratorExpr>)) +
                 append<&ast::ClassMember::modifiers>(
                     as<ast::Modifier::isStatic>(kw<"static">)) +
                 assign<&ast::ClassMember::body>(ref<ContextBlock<false>>))  //
             |
             (  // `abstract name(...): T;` / field
                 many(append<&ast::ClassMember::decorators>(
                     ref<DecoratorExpr>)) +
                 option(assign<&ast::ClassMember::accessibility>(AccessMod)) +
                 assign<&ast::ClassMember::abstractDecl>(ref<AbstractDecl>))  //
             | (  // method, getter or setter
                   MemberBase +
                   (((flag<&ast::ClassMember::isGenerator>(lit<"*">) +
                      ClassMethodTail<true>) |
                     ClassMethodTail<false>)  //
                    | (flag<&ast::ClassMember::isGetter>(kw<"get">) +
                       ClassMemberKey + lit<"("> + lit<")"> +
                       option(assign<&ast::ClassMember::returnType>(
                           ref<SharedTypeAnnotation>)) +
                       option(assign<&ast::ClassMember::body>(
                           ref<ContextFunctionBody<false>>)))  //
                    | (flag<&ast::ClassMember::isSetter>(kw<"set">) +
                       ClassMemberKey + lit<"("> +
                       ParamTailFor<&ast::ClassMember::params, false> +
                       option(assign<&ast::ClassMember::body>(
                           ref<ContextFunctionBody<false>>)))))  //
             | (  // index signature
                   MemberBase + flag<&ast::ClassMember::isIndex>(lit<"[">) +
                   assign<&ast::ClassMember::indexName>(ref<ContextualName>) +
                   lit<":"> +
                   assign<&ast::ClassMember::indexKeyType>(ref<SharedType>) +
                   lit<"]"> +
                   assign<&ast::ClassMember::typeAnnotation>(
                       ref<SharedTypeAnnotation>) +
                   Eos)  //
             // A field ends at `;`, a line break or `}`: without it a modifier
             // word reads as a field of its own (`readonly type: T` as two).
             | (  // a field, optionally static
                   MemberBase + ClassMemberKey +
                   option(flag<&ast::ClassMember::optional>(lit<"?">)) +
                   option(flag<&ast::ClassMember::definite>(lit<"!">)) +
                   option(assign<&ast::ClassMember::typeAnnotation>(
                       ref<SharedTypeAnnotation>)) +
                   option(lit<"="> + assign<&ast::ClassMember::value>(
                                         ref<ContextAssign<false>>)) +
                   Eos)> {};

  template <auto Ptr>
  static constexpr auto ClassBodyFor =
      lit<"{"> + many(append<Ptr>(ref<ClassMember>) | lit<";">) + lit<"}">;

  // A plain type reference reads as one; any other expression (a call, a
  // parenthesised cast) lands in the expression member.
  template <auto SuperPtr, auto ExprPtr, auto ImplPtr>
  static constexpr auto ClassHeritageFor =
      option(kw<"extends"> + (assign<SuperPtr>(NameReference)  //
                              | assign<ExprPtr>(ref<PostfixExpr>))) +
      option(kw<"implements"> + some(append<ImplPtr>(NameReference), lit<",">));

  // No decorator list here: a decorator applies to a class declaration,
  // never to the expression form.
  struct ClassExpr_
      : rule<option(flag<&ast::ClassExpr::isAbstract>(kw<"abstract">)) +
             kw<"class"> +
             option(assign<&ast::ClassExpr::name>(ref<ContextualName>)) +
             TypeParamsClauseFor<&ast::ClassExpr::typeParams> +
             ClassHeritageFor<&ast::ClassExpr::superClass,
                              &ast::ClassExpr::superExpr,
                              &ast::ClassExpr::implementsClause> +
             ClassBodyFor<&ast::ClassExpr::members>> {};

  static constexpr auto ClassDecorators =
      many(append<&ast::ClassDecl::decorators>(ref<DecoratorExpr>));

  struct ClassDeclaration
      : rule<ClassDecorators +
             DeclareFor<&ast::ClassDecl::isDeclare> +
             option(flag<&ast::ClassDecl::isAbstract>(kw<"abstract">)) +
             kw<"class"> + assign<&ast::ClassDecl::name>(ref<RawId>) +
             TypeParamsClauseFor<&ast::ClassDecl::typeParams> +
             ClassHeritageFor<&ast::ClassDecl::superClass,
                              &ast::ClassDecl::superExpr,
                              &ast::ClassDecl::implementsClause> +
             ClassBodyFor<&ast::ClassDecl::members>> {};

  // -- Interfaces / type alias / enum / namespace / abstract ----
  struct InterfaceDeclaration
      : rule<DeclareFor<&ast::InterfaceDecl::isDeclare> + kw<"interface"> +
             assign<&ast::InterfaceDecl::name>(ref<RawId>) +
             TypeParamsClauseFor<&ast::InterfaceDecl::typeParams> +
             option(
                 kw<"extends"> +
                 some(append<&ast::InterfaceDecl::extendsClause>(NameReference),
                      lit<",">)) +
             lit<"{"> + TypeMembers<&ast::InterfaceDecl::members> + lit<"}"> +
             option(lit<";">)> {};

  struct TypeAliasDeclaration
      : rule<DeclareFor<&ast::TypeAliasDecl::isDeclare> + kw<"type"> +
             assign<&ast::TypeAliasDecl::name>(ref<RawId>) +
             TypeParamsClauseFor<&ast::TypeAliasDecl::typeParams> + lit<"="> +
             assign<&ast::TypeAliasDecl::type>(ref<SharedType>) + Eos> {};

  struct EnumMember
      : rule<assign<&ast::EnumMember::key>(PropKey) +
             option(lit<"="> + assign<&ast::EnumMember::value>(
                                   ref<ContextAssign<GeneratorContext>>))> {};

  struct EnumDeclaration
      : rule<DeclareFor<&ast::EnumDecl::isDeclare> +
             option(flag<&ast::EnumDecl::isConst>(kw<"const">)) + kw<"enum"> +
             assign<&ast::EnumDecl::name>(ref<RawId>) + lit<"{"> +
             many(append<&ast::EnumDecl::members>(ref<EnumMember>), lit<",">,
                  trailing) +
             lit<"}">> {};

  static constexpr auto NamespaceBody =
      lit<"{"> +
      many(append<&ast::NamespaceDecl::body>(
          ref<ContextStatement<GeneratorContext>>)) +
      lit<"}">;

  // The name stays on the keyword's line: `module` and `namespace` are plain
  // names too.
  struct NamespaceDeclaration
      : rule<DeclareFor<&ast::NamespaceDecl::isDeclare> +
             ((assign<&ast::NamespaceDecl::kind>(kw<"namespace">) + !LineBreak +
               assign<&ast::NamespaceDecl::name>(ref<QualifiedName>) +
               NamespaceBody)  //
              | (assign<&ast::NamespaceDecl::kind>(kw<"module">) + !LineBreak +
                 ((assign<&ast::NamespaceDecl::name>(ref<QualifiedName>) +
                   NamespaceBody)  //
                  | (assign<&ast::NamespaceDecl::name>(ref<STRING>) +
                     (NamespaceBody | Eos))))  //
              | (assign<&ast::NamespaceDecl::kind>(kw<"global">) +
                 NamespaceBody))> {};

  // `abstract name: Type;`: a bare declarator, no `var`/`let`/`const` --
  // kept narrow to this one caller instead of widening `VariableStatement`
  // itself, which would put a bare identifier back at the head of every
  // statement position.
  struct AbstractDeclarator_
      : rule<assign<&ast::Declarator::id>(ref<Assignable>) +
             option(flag<&ast::Declarator::optional>(lit<"?">)) +
             option(assign<&ast::Declarator::typeAnnotation>(
                 ref<SharedTypeAnnotation>)) +
             option(lit<"="> + assign<&ast::Declarator::init>(
                                   ref<ContextAssign<GeneratorContext>>))> {};

  struct AbstractFieldDecl
      : rule<option(flag<&ast::VarDecl::isReadonly>(kw<"readonly">)) +
             append<&ast::VarDecl::declarations>(ref<AbstractDeclarator_>)> {};

  struct AbstractDecl
      : rule<(kw<"abstract"> + assign<&ast::AbstractDecl::name>(ref<AnyName>) +
              TypeParamsClauseFor<&ast::AbstractDecl::typeParams> + lit<"("> +
              ParamTailFor<&ast::AbstractDecl::params> +
              option(assign<&ast::AbstractDecl::returnType>(
                  ref<SharedTypeAnnotation>)) +
              Eos)  //
             | (kw<"abstract"> + flag<&ast::AbstractDecl::isGetter>(kw<"get">) +
                assign<&ast::AbstractDecl::name>(ref<AnyName>) + lit<"("> +
                lit<")"> +
                option(assign<&ast::AbstractDecl::returnType>(
                    ref<SharedTypeAnnotation>)) +
                Eos)  //
             | (kw<"abstract"> + flag<&ast::AbstractDecl::isSetter>(kw<"set">) +
                assign<&ast::AbstractDecl::name>(ref<AnyName>) + lit<"("> +
                ParamTailFor<&ast::AbstractDecl::params> + Eos)  //
             | (kw<"abstract"> + assign<&ast::AbstractDecl::declaration>(
                                     ref<VariableStatement>))  //
             |
             (kw<"abstract"> +
              assign<&ast::AbstractDecl::declaration>(ref<AbstractFieldDecl>) +
              Eos)> {};

  // Resource for-header initializers keep NoIn through concise arrows;
  // parentheses, arguments and function blocks use ordinary expressions.
  struct NoInArrowFunctionExpr
      : rule<ArrowFunctionBody<ContextNoInAssign<false>>> {};
  struct NoInRelationalExpr
      : rule<(create<ast::AsExpr>(
                  assign<&ast::AsExpr::expression>(ref<NoInRelationalExpr>) +
                  !LineBreak + kw<"as"> +
                  assign<&ast::AsExpr::target>(ref<SharedType>)) +
              AssertionTail) |
             (create<ast::SatisfiesExpr>(
                  assign<&ast::SatisfiesExpr::expression>(
                      ref<NoInRelationalExpr>) +
                  !LineBreak + kw<"satisfies"> +
                  assign<&ast::SatisfiesExpr::target>(ref<SharedType>)) +
              AssertionTail) |
             (assign<&ast::BinaryExpr::left>(ref<NoInRelationalExpr>) +
              assign<&ast::BinaryExpr::op>(RelationalOpNoIn) +
              assign<&ast::BinaryExpr::right>(ref<ShiftExpr>)) |
             ref<ShiftExpr>> {};
  struct NoInBinaryExpr
      : infix<NoInRelationalExpr, ast::BinaryExpr, BinaryLevels> {};
  struct NoInConditionalExpr
      : rule<(assign<&ast::ConditionalExpr::test>(ref<NoInBinaryExpr>) +
              lit<"?", !cr<"?"> + !(lit<"."> + !d)> +
              assign<&ast::ConditionalExpr::consequent>(
                  ref<ContextAssign<GeneratorContext>>) +
              lit<":"> +
              assign<&ast::ConditionalExpr::alternate>(ref<NoInAssignExpr>)) |
             ref<NoInBinaryExpr>> {};
  struct NoInAssignExpr
      : rule<AssignmentBody<NoInBinaryExpr, NoInConditionalExpr, NoInAssignExpr,
                            NoInArrowFunctionExpr>> {};
  struct NoInExpression
      : infix<NoInAssignExpr, ast::BinaryExpr, left(lit<",">)> {};

  // -- Assignable (var/let/const target, parameter, for-in/of target) ----
  static constexpr auto Binding =
      ref<Ident> | ref<ArrayLiteral> | ref<ObjectLiteral>;
  // Keep the spelling of reserved binding names for a targeted diagnostic.
  struct Assignable
      : rule<Binding | assign<&ast::Ident::name>(StrictReserved)> {};

  // -- Statements ----

  template <class Initializer>
  static constexpr auto DeclaratorBody =
      assign<&ast::Declarator::id>(ref<Assignable>) +
      option(flag<&ast::Declarator::definite>(lit<"!", !cr<"=">>)) +
      option(
          assign<&ast::Declarator::typeAnnotation>(ref<SharedTypeAnnotation>)) +
      option(lit<"="> + assign<&ast::Declarator::init>(ref<Initializer>));
  struct Declarator_ : rule<DeclaratorBody<AssignExpr>> {};
  struct ForDeclarator : rule<DeclaratorBody<NoInAssignExpr>> {};

  static constexpr auto BindingStart = ref<IdentName> | lit<"{">;
  static constexpr auto ResourceFollower = !LineBreak + BindingStart;
  static constexpr auto ResourceHead =
      option(kw<"await">) + kw<"using"> + ResourceFollower;
  // In a for-header, of names a binding before =, ; or :, even across a
  // newline.
  static constexpr auto ResourceForHead =
      (kw<"using"> + ((kw<"of"> + (lit<"="> | lit<";"> | lit<":">)) |
                      (!kw<"of"> + ResourceFollower))) |
      (kw<"await"> + kw<"using"> + ResourceFollower);
  static constexpr auto ResourceKind =
      option(flag<&ast::VarDecl::isAwaitUsing>(kw<"await">)) +
      assign<&ast::VarDecl::kind>(kw<"using">);
  template <class Initializer>
  static constexpr auto ResourceTypeAndInit =
      option(
          assign<&ast::Declarator::typeAnnotation>(ref<SharedTypeAnnotation>)) +
      option(lit<"="> + assign<&ast::Declarator::init>(ref<Initializer>));
  struct ResourceDeclarator
      : rule<assign<&ast::Declarator::id>(Binding) +
             option(!LineBreak +
                    flag<&ast::Declarator::definite>(lit<"!", !cr<"=">>)) +
             ResourceTypeAndInit<AssignExpr>> {};
  struct ResourceForDeclarator
      : rule<assign<&ast::Declarator::id>(Binding) +
             ResourceTypeAndInit<NoInAssignExpr>> {};
  static constexpr auto ResourceListElementStart =
      ref<IdentName> | ref<PrivateId> | lit<"["> | lit<"{">;
  static constexpr auto ResourceTrailingComma =
      flag<&ast::VarDecl::hasTrailingComma>(lit<",">) +
      !ResourceListElementStart;
  struct ResourceStatement
      : rule<option(flag<&ast::VarDecl::isDeclare>(kw<"declare">) +
                    !LineBreak) +
             ResourceKind + !LineBreak + &BindingStart +
             some(append<&ast::VarDecl::declarations>(ref<ResourceDeclarator>),
                  lit<",">) +
             option(ResourceTrailingComma) + Eos> {};
  static constexpr auto EmptyResourceForList =
      &(kw<"of"> + ref<IdentName> + lit<")">);
  struct ResourceForDeclList
      : rule<&ResourceForHead + ResourceKind +
             (EmptyResourceForList | (!EmptyResourceForList +
                                      some(append<&ast::VarDecl::declarations>(
                                               ref<ResourceForDeclarator>),
                                           lit<",">) +
                                      option(ResourceTrailingComma)))> {};

  static constexpr auto VarKind = kw<"var", "let", "const">;

  struct VarDeclList
      : rule<assign<&ast::VarDecl::kind>(VarKind) +
             some(append<&ast::VarDecl::declarations>(ref<ForDeclarator>),
                  lit<",">)> {};

  struct BareDeclarator_ : rule<assign<&ast::Declarator::id>(
                                    ref<ArrayLiteral> | ref<ObjectLiteral>) +
                                option(assign<&ast::Declarator::typeAnnotation>(
                                    ref<SharedTypeAnnotation>)) +
                                lit<"="> +
                                assign<&ast::Declarator::init>(
                                    ref<ContextAssign<GeneratorContext>>)> {};

  // A statement that opens on `{` is a block: an object destructuring
  // assignment there is written in parentheses, as an expression.
  struct VariableStatement
      : rule<(!lit<"{"> +
              append<&ast::VarDecl::declarations>(ref<BareDeclarator_>) +
              Eos)  //
             | (option(assign<&ast::VarDecl::accessibility>(AccessMod)) +
                assign<&ast::VarDecl::kind>(VarKind) +
                option(flag<&ast::VarDecl::isReadonly>(kw<"readonly">)) +
                some(append<&ast::VarDecl::declarations>(ref<Declarator_>),
                     lit<",">) +
                Eos)  //
             | (flag<&ast::VarDecl::isDeclare>(kw<"declare">) + !LineBreak +
                assign<&ast::VarDecl::kind>(VarKind) +
                some(append<&ast::VarDecl::declarations>(ref<Declarator_>),
                     lit<",">) +
                Eos)> {};

  // What opens a declaration opens no expression statement.
  static constexpr auto DeclarationStart =
      kw<"class", "function"> | (kw<"abstract"> + !LineBreak + kw<"class">) |
      (kw<"async"> + !LineBreak + kw<"function">);
  struct ExpressionStatement
      : rule<!(lit<"{"> | DeclarationStart | ResourceHead |
               (kw<"let"> + (BindingStart | lit<"[">))) +
             assign<&ast::ExprStmt::expression>(
                 ref<ContextExpression<GeneratorContext>>) +
             Eos> {};

  struct BlockStmt_ : rule<lit<"{"> +
                           many(append<&ast::BlockStmt::body>(
                               ref<ContextStatement<GeneratorContext>>)) +
                           lit<"}">> {};

  struct FunctionBody : rule<lit<"{"> +
                             many(append<&ast::BlockStmt::body>(
                                 ref<ContextStatement<GeneratorContext>>)) +
                             lit<"}">> {};

  struct IfStatement
      : rule<kw<"if"> + lit<"("> +
             assign<&ast::IfStmt::test>(
                 ref<ContextExpression<GeneratorContext>>) +
             lit<")"> +
             assign<&ast::IfStmt::consequent>(
                 ref<ContextStatement<GeneratorContext>>) +
             option(commit(kw<"else">,
                           assign<&ast::IfStmt::alternate>(
                               ref<ContextStatement<GeneratorContext>>)))> {};

  struct DoWhileStatement : rule<kw<"do"> +
                                 assign<&ast::DoWhileStmt::body>(
                                     ref<ContextStatement<GeneratorContext>>) +
                                 kw<"while"> + lit<"("> +
                                 assign<&ast::DoWhileStmt::test>(
                                     ref<ContextExpression<GeneratorContext>>) +
                                 lit<")"> + option(lit<";">)> {};

  struct WhileStatement : rule<kw<"while"> + lit<"("> +
                               assign<&ast::WhileStmt::test>(
                                   ref<ContextExpression<GeneratorContext>>) +
                               lit<")"> +
                               assign<&ast::WhileStmt::body>(
                                   ref<ContextStatement<GeneratorContext>>)> {};

  struct ForClassicStatement
      : rule<kw<"for"> + lit<"("> +
             option(assign<&ast::ForStmt::initDecl>(ref<VarDeclList> |
                                                    ref<ResourceForDeclList>) |
                    assign<&ast::ForStmt::initExpr>(!ResourceForHead +
                                                    ref<NoInExpression>)) +
             lit<";"> +
             option(assign<&ast::ForStmt::test>(
                 ref<ContextExpression<GeneratorContext>>)) +
             lit<";"> +
             option(assign<&ast::ForStmt::update>(
                 ref<ContextExpression<GeneratorContext>>)) +
             lit<")"> +
             assign<&ast::ForStmt::body>(
                 ref<ContextStatement<GeneratorContext>>)> {};

  // All for-header declarations share the native NoIn initializer shape.
  struct ForBindingDecl
      : rule<assign<&ast::VarDecl::kind>(VarKind) +
             append<&ast::VarDecl::declarations>(ref<ForDeclarator>)> {};

  struct ForInStatement
      : rule<kw<"for"> + lit<"("> +
             (assign<&ast::ForInStmt::leftDecl>(ref<ForBindingDecl> |
                                                ref<ResourceForDeclList>)  //
              | assign<&ast::ForInStmt::leftExpr>(!ResourceForHead +
                                                  ref<UnaryExpr>)) +
             kw<"in"> +
             assign<&ast::ForInStmt::right>(
                 ref<ContextExpression<GeneratorContext>>) +
             lit<")"> +
             assign<&ast::ForInStmt::body>(
                 ref<ContextStatement<GeneratorContext>>)> {};

  struct ForOfStatement
      : rule<kw<"for"> + option(flag<&ast::ForOfStmt::isAwait>(kw<"await">)) +
             lit<"("> +
             (assign<&ast::ForOfStmt::leftDecl>(ref<ForBindingDecl> |
                                                ref<ResourceForDeclList>)  //
              | assign<&ast::ForOfStmt::leftExpr>(!ResourceForHead +
                                                  ref<UnaryExpr>)) +
             kw<"of"> +
             assign<&ast::ForOfStmt::right>(
                 ref<ContextAssign<GeneratorContext>>) +
             option(kw<"as"> +
                    assign<&ast::ForOfStmt::asType>(ref<SharedType>)) +
             lit<")"> +
             assign<&ast::ForOfStmt::body>(
                 ref<ContextStatement<GeneratorContext>>)> {};

  struct IterationStatement
      : rule<ref<DoWhileStatement> | ref<WhileStatement> | ref<ForOfStatement> |
             ref<ForInStatement> | ref<ForClassicStatement>> {};

  static constexpr auto LabelName = [] {
    if constexpr (GeneratorContext)
      return ref<GeneratorIdentName>;
    else
      return ref<IdentName>;
  }();
  struct ContinueStatement
      : rule<kw<"continue"> +
             option(!LineBreak + assign<&ast::ContinueStmt::label>(LabelName)) +
             Eos> {};

  struct BreakStatement
      : rule<kw<"break"> +
             option(!LineBreak + assign<&ast::BreakStmt::label>(LabelName)) +
             Eos> {};

  struct ReturnStatement
      : rule<kw<"return"> +
             option(!LineBreak +
                    assign<&ast::ReturnStmt::argument>(
                        ref<ContextExpression<GeneratorContext>>)) +
             Eos> {};

  struct ThrowStatement : rule<kw<"throw"> + !LineBreak +
                               assign<&ast::ThrowStmt::argument>(
                                   ref<ContextExpression<GeneratorContext>>) +
                               Eos> {};

  struct WithStatement : rule<kw<"with"> + lit<"("> +
                              assign<&ast::WithStmt::object>(
                                  ref<ContextExpression<GeneratorContext>>) +
                              lit<")"> +
                              assign<&ast::WithStmt::body>(
                                  ref<ContextStatement<GeneratorContext>>)> {};

  struct LabelledStatement
      : rule<assign<&ast::LabeledStmt::label>(LabelName) + lit<":"> +
             assign<&ast::LabeledStmt::body>(
                 ref<ContextStatement<GeneratorContext>>)> {};

  struct CaseClause : rule<kw<"case"> +
                           assign<&ast::SwitchCase::test>(
                               ref<ContextExpression<GeneratorContext>>) +
                           lit<":"> +
                           many(append<&ast::SwitchCase::consequent>(
                               ref<ContextStatement<GeneratorContext>>))> {};
  struct DefaultClause : rule<kw<"default"> + lit<":"> +
                              many(append<&ast::SwitchCase::consequent>(
                                  ref<ContextStatement<GeneratorContext>>))> {};

  struct SwitchStatement
      : rule<kw<"switch"> + lit<"("> +
             assign<&ast::SwitchStmt::discriminant>(
                 ref<ContextExpression<GeneratorContext>>) +
             lit<")"> + lit<"{"> +
             many(append<&ast::SwitchStmt::cases>(ref<CaseClause>)) +
             option(append<&ast::SwitchStmt::cases>(ref<DefaultClause>) +
                    many(append<&ast::SwitchStmt::cases>(ref<CaseClause>))) +
             lit<"}">> {};

  struct CatchClause_
      : rule<kw<"catch"> +
             option(lit<"("> +
                    assign<&ast::CatchClause::param>(ref<Assignable>) +
                    option(assign<&ast::CatchClause::typeAnnotation>(
                        ref<SharedTypeAnnotation>)) +
                    lit<")">) +
             assign<&ast::CatchClause::body>(ref<BlockStmt_>)> {};

  struct TryStatement
      : rule<kw<"try"> + assign<&ast::TryStmt::block>(ref<BlockStmt_>) +
             ((assign<&ast::TryStmt::handler>(ref<CatchClause_>) +
               option(kw<"finally"> +
                      assign<&ast::TryStmt::finalizer>(ref<BlockStmt_>)))  //
              | (kw<"finally"> +
                 assign<&ast::TryStmt::finalizer>(ref<BlockStmt_>)))> {};

  template <bool Generator>
  static constexpr auto FunctionDeclarationTail =
      FunctionSignatureFor<Generator, &ast::FunctionDecl::typeParams,
                           &ast::FunctionDecl::params,
                           &ast::FunctionDecl::returnType> +
      (assign<&ast::FunctionDecl::body>(ref<ContextFunctionBody<Generator>>) |
       Eos);
  struct FunctionDeclaration
      : rule<DeclareFor<&ast::FunctionDecl::isDeclare> +
             option(flag<&ast::FunctionDecl::isAsync>(kw<"async">) +
                    !LineBreak) +
             kw<"function"> +
             ((flag<&ast::FunctionDecl::isGenerator>(lit<"*">) +
               assign<&ast::FunctionDecl::name>(ref<RawId>) +
               FunctionDeclarationTail<true>) |
              (assign<&ast::FunctionDecl::name>(ref<RawId>) +
               FunctionDeclarationTail<false>))> {};

  struct Statement
      : rule<ref<BlockStmt_> | ref<ResourceStatement> | ref<VariableStatement> |
             ref<ImportStatement> | ref<ImportEqualsStatement> |
             ref<NamespaceExportDeclaration> | ref<ExportStatement> |
             ref<EmptyStatement> | ref<ClassDeclaration> |
             ref<FunctionDeclaration> | ref<InterfaceDeclaration> |
             ref<IfStatement> | ref<IterationStatement> | ref<ReturnStatement> |
             ref<BreakStatement> | ref<ContinueStatement> |
             ref<SwitchStatement> | ref<ThrowStatement> |
             ref<TypeAliasDeclaration> | ref<EnumDeclaration> |
             ref<NamespaceDeclaration> | ref<WithStatement> |
             ref<DebuggerStatement> | ref<LabelledStatement> |
             ref<TryStatement> | ref<AbstractDecl> | ref<ExpressionStatement>> {
  };

  // -- Modules ----
  static constexpr auto ImportBinding = [] {
    if constexpr (GeneratorContext)
      return ref<GeneratorBindingName>;
    else
      return ref<AnyName>;
  }();
  // `type` leads a specifier as a modifier or as the name itself: the words
  // after it say which (`type`, `type as`, `type as as`, `type as as as`).
  struct ImportSpecifier
      : rule<option(flag<&ast::ImportSpecifier::isTypeOnly>(kw<"type">)) +
             assign<&ast::ImportSpecifier::imported>(ref<ModuleExportName>) +
             option(kw<"as"> +
                    assign<&ast::ImportSpecifier::local>(ImportBinding))> {};

  static constexpr auto ImportNamedList =
      lit<"{"> +
      many(append<&ast::ImportStmt::specifiers>(ref<ImportSpecifier>), lit<",">,
           trailing) +
      lit<"}">;

  struct ImportNamespace
      : rule<flag<&ast::ImportSpecifier::isNamespace>(lit<"*">) + kw<"as"> +
             assign<&ast::ImportSpecifier::local>(ImportBinding)> {};

  struct ImportDefault
      : rule<assign<&ast::ImportSpecifier::local>(ImportBinding)> {};

  struct ImportStatement
      : rule<kw<"import"> +
             option(
                 ((flag<&ast::ImportStmt::isDeferred>(kw<"defer">) +
                   append<&ast::ImportStmt::specifiers>(ref<ImportNamespace>)) |
                  (option(flag<&ast::ImportStmt::isTypeOnly>(kw<"type"> +
                                                             !kw<"from">)) +
                   ((append<&ast::ImportStmt::specifiers>(ref<ImportDefault>) +
                     option(lit<","> + (append<&ast::ImportStmt::specifiers>(
                                            ref<ImportNamespace>) |
                                        ImportNamedList))) |
                    append<&ast::ImportStmt::specifiers>(ref<ImportNamespace>) |
                    ImportNamedList))) +
                 kw<"from">) +
             assign<&ast::ImportStmt::source>(ref<STRING>) +
             ImportAttributesFor<&ast::ImportStmt::attributes> + Eos> {};

  struct ImportEqualsStatement
      : rule<kw<"import"> +
             option(flag<&ast::ImportEqualsDecl::isTypeOnly>(kw<"type">)) +
             assign<&ast::ImportEqualsDecl::name>(ImportBinding) + lit<"="> +
             ((kw<"require"> + lit<"("> +
               assign<&ast::ImportEqualsDecl::source>(ref<STRING>) +
               lit<")">)  //
              | assign<&ast::ImportEqualsDecl::entity>(ref<QualifiedName>)) +
             Eos> {};

  struct NamespaceExportDeclaration
      : rule<kw<"export"> + kw<"as"> + kw<"namespace"> +
             assign<&ast::NamespaceExportDecl::name>(ref<RawId>) + Eos> {};

  // Functions and classes can omit their name in a default export.
  struct DefaultFunctionDeclaration
      : rule<option(flag<&ast::FunctionDecl::isAsync>(kw<"async">) +
                    !LineBreak) +
             kw<"function"> +
             ((flag<&ast::FunctionDecl::isGenerator>(lit<"*">) +
               option(assign<&ast::FunctionDecl::name>(ref<RawId>)) +
               FunctionDeclarationTail<true>) |
              (option(assign<&ast::FunctionDecl::name>(ref<RawId>)) +
               FunctionDeclarationTail<false>))> {};

  struct DefaultClassDeclaration
      : rule<ClassDecorators +
             option(flag<&ast::ClassDecl::isAbstract>(kw<"abstract">) +
                    !LineBreak) +
             kw<"class"> +
             option(assign<&ast::ClassDecl::name>(ref<ContextualName>)) +
             TypeParamsClauseFor<&ast::ClassDecl::typeParams> +
             ClassHeritageFor<&ast::ClassDecl::superClass,
                              &ast::ClassDecl::superExpr,
                              &ast::ClassDecl::implementsClause> +
             ClassBodyFor<&ast::ClassDecl::members>> {};

  // Named exports accept more declaration kinds than default exports.
  struct ExportDeclaration_
      : rule<ref<ResourceStatement> | ref<VariableStatement> |
             ref<ClassDeclaration> | ref<FunctionDeclaration> |
             ref<InterfaceDeclaration> | ref<TypeAliasDeclaration> |
             ref<EnumDeclaration> | ref<NamespaceDeclaration> |
             ref<ImportEqualsStatement>> {};

  struct ExportStatement
      : rule<many(append<&ast::ExportStmt::decorators>(ref<DecoratorExpr>)) +
             kw<"export"> +
             ((flag<&ast::ExportStmt::isDefault>(kw<"default">) +
               (assign<&ast::ExportStmt::declaration>(
                    ref<DefaultFunctionDeclaration> |
                    ref<DefaultClassDeclaration> |
                    (&kw<"interface"> + ref<InterfaceDeclaration>))  //
                | (!(DeclarationStart | kw<"interface">) +
                   assign<&ast::ExportStmt::defaultExpr>(
                       ref<ContextAssign<GeneratorContext>>) +
                   Eos)))  //
              | (flag<&ast::ExportStmt::isEquals>(lit<"=">) +
                 assign<&ast::ExportStmt::defaultExpr>(
                     ref<ContextAssign<GeneratorContext>>) +
                 Eos)  //
              | (option(flag<&ast::ExportStmt::isTypeOnly>(kw<"type">)) +
                 flag<&ast::ExportStmt::isNamespace>(lit<"*">) +
                 option(kw<"as"> + append<&ast::ExportStmt::specifiers>(
                                       ref<ExportStarSpecifier>)) +
                 kw<"from"> + assign<&ast::ExportStmt::source>(ref<STRING>) +
                 ImportAttributesFor<&ast::ExportStmt::attributes> + Eos)  //
              | (option(flag<&ast::ExportStmt::isTypeOnly>(kw<"type">)) +
                 ExportNamedList +
                 option(kw<"from"> +
                        assign<&ast::ExportStmt::source>(ref<STRING>) +
                        ImportAttributesFor<&ast::ExportStmt::attributes>) +
                 Eos)  //
              |
              assign<&ast::ExportStmt::declaration>(ref<ExportDeclaration_>))> {
  };

  struct Program_ : rule<option(gap::none + assign<&ast::Program::prologue>(
                                                ref<PROLOGUE>)) +
                         many(append<&ast::Program::body>(
                             ref<ContextStatement<GeneratorContext>>))> {};

  using entry = Program_;
  using ignored = WS;
  // A keyword may not run into a name's byte, past ASCII included.
  static constexpr auto word_boundary = IdentifierContinue | cr<R"(\\)">;
  using hidden = list<SL_COMMENT, ML_COMMENT, HTML_COMMENT, CDATA_COMMENT>;
  // Soft keywords (`ContextualKeyword`, `get`/`set` included) are spelled
  // once, referenced both as the keyword and, through `AllKeywords`, as a
  // name, so a state that reads both decides by what follows.
};

// Complete both envelopes while their cross-context bridge classes are still
// only declarations. ADL must not instantiate a later nested rule while an
// earlier auto fragment in that same envelope is being deduced.
struct TypeScript : TypeScriptContext<false> {};
struct GeneratorContextRules : TypeScriptContext<true> {};

template <bool Generator>
struct ContextExpression : TypeScriptContext<Generator>::Expression {};
template <bool Generator>
struct ContextUnary : TypeScriptContext<Generator>::UnaryExpr {};
template <bool Generator>
struct ContextStatement : TypeScriptContext<Generator>::Statement {};
template <bool Generator>
struct ContextParam : TypeScriptContext<Generator>::ParamItem {};
template <bool Generator>
struct ContextFunctionBody : TypeScriptContext<Generator>::FunctionBody {};
template <bool Generator>
struct ContextBlock : TypeScriptContext<Generator>::BlockStmt_ {};
template <bool Generator>
struct ContextAssign : TypeScriptContext<Generator>::AssignExpr {};
template <bool Generator>
struct ContextNoInAssign : TypeScriptContext<Generator>::NoInAssignExpr {};
template <bool Generator>
struct ContextMethod : TypeScriptContext<Generator>::GenericMethodBody {};
struct SharedType : TypeScriptContext<false>::Type_ {};
struct SharedTypeAnnotation : TypeScriptContext<false>::TypeAnnotation {};
struct SharedTypeReference : TypeScriptContext<false>::TypeReference {};
struct SharedTypeMember : TypeScriptContext<false>::TypeMember {};
struct SharedTypeParam : TypeScriptContext<false>::TypeParam {};

}  // namespace typescript
