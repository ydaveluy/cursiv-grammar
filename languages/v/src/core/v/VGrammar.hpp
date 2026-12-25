// The V language: its grammar. A handful of shared-prefix rewrites keep
// two syntactically identical spellings (a selector and
// a package-qualified name, a call and a conversion) from forking the parse
// on every occurrence.
#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "v/ast.hpp"

namespace v {

struct V : cursiv::GrammarSpec {
  struct Type;
  struct Expression;
  struct Block;
  struct Statement;
  struct LabelStmt;
  struct Signature;
  struct Result_;
  struct Param;
  struct NamedType;
  struct QualifiedType;
  struct ArrayType;
  struct FunctionType;
  struct MethodSpec;
  struct InterfaceType;
  struct MapType;
  struct TypeLit;
  struct KeyedElement;
  struct LiteralValue;
  struct LiteralType;
  struct CompositeLit;
  struct ArrayLit;
  struct FunctionLit;
  struct Operand;
  struct ComptimeCall;
  struct PrimaryExpr;
  struct ExprStmt;
  struct IncDecStmt;
  struct AssignStmt;
  struct SimpleStmt;
  struct ReturnStmt;
  struct BreakStmt;
  struct ContinueStmt;
  struct IfStmt;
  struct InterpolatedStringLiteral;
  struct ForStmt;
  struct ConstSpec;
  struct ConstDecl;
  struct VarDecl;
  struct PlainVarDecl;
  struct FieldDecl;
  struct StructDecl;
  struct FunctionDecl;
  struct TopLevelDecl;
  struct ModuleClause;
  struct ImportSpec;
  struct SourceFile;
  struct SizeofExpr;

  // V 0.4.12 uses ASCII identifiers.
  static constexpr auto word_boundary = cr<"_a-zA-Z0-9">;

  // -- Trivia ---- WS and TERMINATOR are one hidden class: `gap::line`
  // reads the raw gap bytes directly, so no separate newline token is
  // needed to tell ASI's boundary condition apart from plain spacing.
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct SL_COMMENT : terminal<lit<"//"> + many(cr<R"(^\r\n)">)> {};
  struct ML_COMMENT
      : terminal<lit<"/*"> +
                 many(ref<ML_COMMENT> | (!lit<"/*"> + !lit<"*/"> + any)) +
                 lit<"*/">> {};

  // A statement ends at a line break, right before `}`, or at EOF --
  // A written semicolon is also a statement terminator.
  static constexpr auto Eos = lit<";"> | gap::line | &lit<"}"> | eof;

  struct IdentifierToken : terminal<cr<"_a-zA-Z"> + many(cr<"_a-zA-Z0-9">)> {};
  static constexpr auto Reserved =
      kw<"assert"> | kw<"struct"> | kw<"if"> | kw<"else"> | kw<"asm"> |
      kw<"return"> | kw<"module"> | kw<"sizeof"> | kw<"isreftype"> |
      kw<"_likely_"> | kw<"_unlikely_"> | kw<"go"> | kw<"goto"> | kw<"const"> |
      kw<"mut"> | kw<"shared"> | kw<"lock"> | kw<"rlock"> | kw<"type"> |
      kw<"for"> | kw<"fn"> | kw<"true"> | kw<"false"> | kw<"continue"> |
      kw<"break"> | kw<"import"> | kw<"unsafe"> | kw<"typeof"> | kw<"dump"> |
      kw<"enum"> | kw<"interface"> | kw<"pub"> | kw<"in"> | kw<"atomic"> |
      kw<"or"> | kw<"__global"> | kw<"union"> | kw<"static"> | kw<"volatile"> |
      kw<"as"> | kw<"defer"> | kw<"match"> | kw<"select"> | kw<"none"> |
      kw<"nil"> | kw<"__offsetof"> | kw<"is"> | kw<"spawn"> | kw<"implements">;
  struct ID : rule<as<std::string_view>(!Reserved + ref<IdentifierToken>)> {};
  struct Identifier : rule<assign<&ast::Ident::name>(ref<ID>)> {};

  static constexpr auto HexDigit = cr<"0-9a-fA-F">;
  static constexpr auto OctalDigit = cr<"0-7">;
  template <auto Digit>
  static constexpr auto DigitRun = Digit + many(option(lit<"_">) + Digit);
  static constexpr auto DecimalRun = DigitRun<d>;
  struct INT_LIT
      : terminal<(lit<"0"> + cr<"xX"> + DigitRun<HexDigit>) |
                 (lit<"0"> + cr<"bB"> + DigitRun<cr<"01">>) |
                 (lit<"0"> + cr<"oO"> + DigitRun<OctalDigit>) | DecimalRun> {};
  struct IntegerLiteral : rule<assign<&ast::IntLit::text>(ref<INT_LIT>)> {};
  static constexpr auto Exponent = cr<"eE"> + option(cr<"+-">) + DecimalRun;
  struct FLOAT_LIT
      : terminal<(DecimalRun + lit<".", !lit<"."> + !(cr<"a-df-zA-DF-Z_">)> +
                  option(DecimalRun) + option(Exponent)) |
                 (DecimalRun + Exponent) |
                 (lit<"."> + DecimalRun + option(Exponent))> {};
  struct FloatingLiteral : rule<assign<&ast::FloatLit::text>(ref<FLOAT_LIT>)> {
  };
  static constexpr auto StrEscape =
      (lit<"\\u"> + repeat<4>(HexDigit)) | (lit<"\\U"> + repeat<8>(HexDigit)) |
      (lit<"\\x"> + repeat<2>(HexDigit)) | (lit<"\\"> + repeat<3>(OctalDigit)) |
      (lit<"\\"> + cr<R"(abfnrtv\\'"$`)">);
  static constexpr auto InterpolationStart =
      lit<"$"> + (lit<"{"> | cr<"_a-zA-Z">);
  struct STRING_LIT
      : terminal<(lit<"r'"> + many(cr<"^'">) + lit<"'">) |
                 (lit<"r\""> + many(cr<R"(^")">) + lit<"\"">) |
                 (lit<"'"> +
                  many(StrEscape | (!InterpolationStart + cr<R"(^'\\)">)) +
                  lit<"'">) |
                 (lit<"\""> +
                  many(StrEscape | (!InterpolationStart + cr<R"(^"\\)">)) +
                  lit<"\"">)> {};
  struct CHAR_LIT
      : terminal<lit<"`"> + (StrEscape | cr<R"(^`\\\r\n)">)+lit<"`">> {};
  struct StringLiteral : rule<ref<InterpolatedStringLiteral> |
                              assign<&ast::StringLit::text>(ref<STRING_LIT>)> {
  };
  struct RuneLiteral : rule<assign<&ast::RuneLit::text>(ref<CHAR_LIT>)> {};
  struct BoolLiteral
      : rule<create<ast::BoolLit>(flag<&ast::BoolLit::value>(kw<"true">) |
                                  kw<"false">)> {};
  struct NoneLiteral : rule<create<ast::NoneLit>(kw<"none">)> {};
  struct NilLiteral : rule<create<ast::NilLit>(kw<"nil">)> {};

  // -- Reusable list tails, parameterised on the member they fill ----
  template <auto Ptr>
  static constexpr auto IdentifierListFor =
      some(append<Ptr>(ref<ID>), lit<",">);

  template <auto Ptr>
  static constexpr auto ExpressionListFor =
      some(append<Ptr>(ref<Expression>), lit<",">);

  template <auto Ptr>
  static constexpr auto ParametersFor =
      lit<"("> +
      option(append<Ptr>(ref<v::V::Param>) +
             many(lit<","> + append<Ptr>(ref<v::V::Param>)) +
             option(lit<",">)) +
      lit<")">;

  // -- Attributes ----

  // A name or a value of an attribute, keywords included.
  static constexpr auto AttributeWord =
      ref<STRING_LIT> | ref<IdentifierToken> | ref<INT_LIT> | ref<FLOAT_LIT>;
  struct AttributeName
      : rule<as<std::string_view>(some(ref<IdentifierToken>, lit<".">) |
                                  ref<STRING_LIT>)> {};
  struct AttributeArgument
      : rule<create<ast::AttributeArgument>(
            option(assign<&ast::AttributeArgument::name>(ref<IdentifierToken>) +
                   lit<":">) +
            assign<&ast::AttributeArgument::value>(AttributeWord))> {};
  // `name`, `name: value`, `name(arguments)` or `if condition ?`.
  struct Attribute
      : rule<create<ast::Attribute>(
                 assign<&ast::Attribute::name>(ref<AttributeName>) +
                 option((lit<":"> +
                         assign<&ast::Attribute::value>(AttributeWord)) |
                        (lit<"("> +
                         option(some(append<&ast::Attribute::args>(
                                         ref<AttributeArgument>),
                                     lit<",">)) +
                         lit<")">)))  //
             | create<ast::Attribute>(
                   kw<"if"> +
                   assign<&ast::Attribute::condition>(ref<Expression>) +
                   option(flag<&ast::Attribute::optional>(lit<"?">)))> {};
  // `@[first; second]`, or one attribute per line. Each `@[` starts a line.
  template <auto Ptr>
  static constexpr auto AttributesFor =
      lit<"@["> +
      some(append<Ptr>(ref<Attribute>), lit<";"> | lit<","> | gap::line) +
      !gap::line + lit<"]"> + (gap::line | !lit<"@[">);
  // The `[T, U]` of a generic declaration: each name is one capital letter.
  struct TYPE_PARAM : terminal<cr<"A-Z"> + !word_boundary> {};
  template <auto Ptr>
  static constexpr auto TypeParamsFor =
      lit<"["> + some(append<Ptr>(ref<TYPE_PARAM>), lit<",">) + !gap::line +
      lit<"]">;

  // -- Types ----

  // `'&'? 'mut'? IDENTIFIER`.
  struct NamedType : rule<create<ast::NamedType>(
                         option(flag<&ast::NamedType::pointer>(lit<"&">)) +
                         option(flag<&ast::NamedType::mut>(kw<"mut">)) +
                         assign<&ast::NamedType::name>(ref<ID>))> {};

  // `name '.' name`, a type position only: an expression-level qualified
  // name is folded into SelectorExpr instead.
  struct QualifiedType
      : rule<create<ast::QualifiedType>(
            assign<&ast::QualifiedType::pkg>(ref<ID>) + lit<"."> +
            assign<&ast::QualifiedType::name>(ref<ID>))> {};

  struct PointerQualifiedType
      : rule<create<ast::QualifiedType>(
            flag<&ast::QualifiedType::pointer>(lit<"&">) +
            assign<&ast::QualifiedType::pkg>(ref<ID>) + lit<"."> +
            assign<&ast::QualifiedType::name>(ref<ID>))> {};

  struct GenericType
      : rule<create<ast::GenericType>(
            assign<&ast::GenericType::base>(ref<NamedType> |
                                            ref<QualifiedType> |
                                            ref<PointerQualifiedType>) +
            gap::none + lit<"["> +
            some(append<&ast::GenericType::args>(ref<Type>), lit<",">) +
            lit<"]">)> {};

  struct ArrayType
      : rule<create<ast::ArrayType>(
            lit<"["> +
            option(assign<&ast::ArrayType::length>(ref<Expression>)) +
            lit<"]"> + assign<&ast::ArrayType::element>(ref<Type>))> {};

  struct FunctionType
      : rule<create<ast::FunctionType>(
            kw<"fn"> + assign<&ast::FunctionType::signature>(ref<Signature>))> {
  };

  struct Param
      : rule<create<ast::Param>(option(flag<&ast::Param::mut>(kw<"mut">)) +
                                option(append<&ast::Param::names>(ref<ID>)) +
                                assign<&ast::Param::type>(ref<Type>))> {};
  struct NamedParam
      : rule<create<ast::Param>(option(flag<&ast::Param::mut>(kw<"mut">)) +
                                append<&ast::Param::names>(ref<ID>) +
                                assign<&ast::Param::type>(ref<Type>))> {};

  struct MethodSpec
      : rule<create<ast::MethodSpec>(
                 assign<&ast::MethodSpec::name>(ref<ID>) +
                 ParametersFor<&ast::MethodSpec::params> +
                 option(!gap::line +
                        assign<&ast::MethodSpec::result>(ref<Result_>)))  //
             | create<ast::MethodSpec>(
                   assign<&ast::MethodSpec::name>(ref<ID>) +
                   assign<&ast::MethodSpec::fieldType>(ref<Type>)) |
             create<ast::MethodSpec>(assign<&ast::MethodSpec::embedded>(
                 ref<NamedType> | ref<QualifiedType>))> {};

  struct InterfaceType
      : rule<create<ast::InterfaceType>(
            kw<"interface"> + assign<&ast::InterfaceType::name>(ref<ID>) +
            option(TypeParamsFor<&ast::InterfaceType::typeParams>) + lit<"{"> +
            many(append<&ast::InterfaceType::methods>(ref<MethodSpec>) + Eos) +
            lit<"}">)> {};

  struct MapType
      : rule<create<ast::MapType>(
            kw<"map"> + lit<"["> + assign<&ast::MapType::key>(ref<Type>) +
            lit<"]"> + assign<&ast::MapType::element>(ref<Type>))> {};

  // Array/function/interface/map types: disjoint from an expression's own
  // start (except `fn`, resolved by FunctionLit's mandatory trailing block),
  // so it is safe to lead a conversion or a type-led call argument with one
  // -- unlike a bare name, which a call already covers.
  struct TypeLit : rule<ref<ArrayType> | ref<FunctionType> | ref<MapType>> {};

  static constexpr auto OptionMarker =
      flag<&ast::OptionType::isResult>(lit<"!">) | lit<"?">;
  static constexpr auto PlainType =
      ref<NamedType> | ref<QualifiedType> | ref<ArrayType> | ref<FunctionType> |
      ref<MapType> | ref<PointerQualifiedType> | ref<GenericType>;
  struct OptionType : rule<create<ast::OptionType>(
                          OptionMarker + !gap::line +
                          assign<&ast::OptionType::element>(PlainType))> {};
  // `fn f() ! {}`: a result that carries no value.
  struct BareOptionType : rule<create<ast::OptionType>(OptionMarker)> {};

  struct Type : rule<PlainType | ref<OptionType>> {};

  struct Result_
      : rule<create<ast::Result_>(
                 option(assign<&ast::Result_::marker>(lit<"!"> | lit<"?">)) +
                 flag<&ast::Result_::isParams>(lit<"(">) +
                 option(
                     some(append<&ast::Result_::params>(ref<Param>), lit<",">) +
                     option(lit<",">)) +
                 lit<")">)  //
             | create<ast::Result_>(assign<&ast::Result_::type>(
                   ref<Type> | ref<BareOptionType>))> {};

  struct Signature : rule<create<ast::Signature>(
                         ParametersFor<&ast::Signature::params> +
                         option(!gap::line + assign<&ast::Signature::result>(
                                                 ref<Result_>)))> {};

  struct TypeParam
      : rule<create<ast::Param>(option(flag<&ast::Param::mut>(kw<"mut">)) +
                                assign<&ast::Param::type>(ref<Type>))> {};
  // A signature with a parameter that has no name: `(int, b string)`.
  struct UnnamedSignature
      : rule<create<ast::Signature>(
            lit<"("> +
            many(append<&ast::Signature::params>(ref<NamedParam>) + lit<",">) +
            append<&ast::Signature::params>(ref<TypeParam>) +
            many(lit<","> + append<&ast::Signature::params>(ref<Param>)) +
            option(lit<",">) + lit<")"> +
            option(!gap::line +
                   assign<&ast::Signature::result>(ref<Result_>)))> {};

  struct NamedSignature
      : rule<create<ast::Signature>(
            lit<"("> +
            option(some(append<&ast::Signature::params>(ref<NamedParam>),
                        lit<",">) +
                   option(lit<",">)) +
            lit<")"> +
            option(!gap::line +
                   assign<&ast::Signature::result>(ref<Result_>)))> {};

  // -- Expressions ----

  struct KeyedElement
      : rule<create<ast::KeyedElement>(
            option(assign<&ast::KeyedElement::key>(ref<Expression> |
                                                   ref<v::V::LiteralValue>) +
                   lit<":">) +
            assign<&ast::KeyedElement::value>(ref<Expression> |
                                              ref<v::V::LiteralValue>))> {};

  // Struct fields may also be separated by a line break.
  struct LiteralValue
      : rule<lit<"{"> +
             option(
                 some(append<&ast::LiteralValue::elements>(ref<KeyedElement>),
                      lit<","> | gap::line) +
                 option(lit<",">)) +
             lit<"}">> {};

  static constexpr auto BuiltinTypeName =
      lit<"int"> | lit<"i8"> | lit<"i16"> | lit<"i32"> | lit<"i64"> |
      lit<"u8"> | lit<"u16"> | lit<"u32"> | lit<"u64"> | lit<"f32"> |
      lit<"f64"> | lit<"isize"> | lit<"usize"> | lit<"bool"> | lit<"string"> |
      lit<"rune"> | lit<"voidptr">;
  // How the `T` of a literal `Name[T]{` may start. An index may start so too.
  static constexpr auto TypeArgumentStart =
      cr<"A-Z&?["> | lit<"map["> | (BuiltinTypeName + cr<",]">);
  // The `.` of a literal's type: a `{` or a `[T` follows the name after it.
  static constexpr auto LiteralDot =
      lit<".", &(many(s) + many(cr<"_a-zA-Z0-9">) +
                 ((many(s) + cr<"{/">) | (lit<"["> + TypeArgumentStart)))>;
  struct QualifiedLiteralType
      : rule<create<ast::QualifiedType>(
            assign<&ast::QualifiedType::pkg>(ref<ID>) + LiteralDot +
            assign<&ast::QualifiedType::name>(ref<ID>))> {};
  struct GenericLiteralType
      : rule<create<ast::GenericType>(
            assign<&ast::GenericType::base>(ref<NamedType> |
                                            ref<QualifiedLiteralType>) +
            gap::none + lit<"[", &TypeArgumentStart> +
            some(append<&ast::GenericType::args>(ref<Type>), lit<",">) +
            lit<"]"> + gap::none)> {};
  struct LiteralType
      : rule<ref<ArrayType> | ref<NamedType> | ref<QualifiedLiteralType> |
             ref<GenericLiteralType>> {};

  struct EmptyLiteralValue
      : rule<create<ast::LiteralValue>(lit<"{"> + lit<"}">)> {};
  struct CompositeLit
      : rule<create<ast::CompositeLit>(
            (assign<&ast::CompositeLit::type>(ref<MapType>) +
             assign<&ast::CompositeLit::value>(ref<EmptyLiteralValue>)) |
            (assign<&ast::CompositeLit::type>(ref<LiteralType>) +
             assign<&ast::CompositeLit::value>(ref<LiteralValue>)))> {};

  struct ArrayLit : rule<create<ast::ArrayLit>(
                        lit<"["> +
                        option(ExpressionListFor<&ast::ArrayLit::elements> +
                               option(lit<",">)) +
                        lit<"]">)> {};

  struct FunctionLit
      : rule<create<ast::FunctionLit>(
            kw<"fn"> +
            assign<&ast::FunctionLit::signature>(ref<NamedSignature>) +
            assign<&ast::FunctionLit::body>(ref<Block>))> {};

  struct MatchArm;
  struct MatchExpr
      : rule<kw<"match"> + assign<&ast::MatchExpr::subject>(ref<Expression>) +
             lit<"{"> +
             many(append<&ast::MatchExpr::arms>(ref<MatchArm>) +
                  option(lit<",">)) +
             lit<"}">> {};
  struct MatchArm
      : rule<(flag<&ast::MatchArm::isElse>(kw<"else">) |
              some(append<&ast::MatchArm::patterns>(ref<Expression>),
                   lit<",">)) +
             assign<&ast::MatchArm::body>(ref<Block>)> {};
  struct EnumValue : rule<lit<"."> + assign<&ast::EnumValue::name>(ref<ID>)> {};
  struct IfExpression : rule<assign<&ast::IfExpr::statement>(ref<IfStmt>)> {};
  struct UnsafeExpression
      : rule<kw<"unsafe"> + lit<"{"> +
             assign<&ast::UnsafeExpr::value>(ref<Expression>) + lit<"}">> {};
  // `sizeof(T)` and `isreftype(T)` take a type or an expression: `[` starts a
  // type.
  struct SizeofExpr
      : rule<create<ast::SizeofExpr>(
            assign<&ast::SizeofExpr::op>(kw<"sizeof"> | kw<"isreftype">) +
            lit<"("> +
            (assign<&ast::SizeofExpr::type>(ref<TypeLit>) |
             (!lit<"["> + assign<&ast::SizeofExpr::value>(ref<Expression>))) +
            lit<")">)> {};
  struct Operand
      : rule<ref<IfExpression> | ref<UnsafeExpression> | ref<MatchExpr> |
             ref<EnumValue> | ref<IntegerLiteral> | ref<FloatingLiteral> |
             ref<StringLiteral> | ref<RuneLiteral> | ref<BoolLiteral> |
             ref<NoneLiteral> | ref<NilLiteral> | ref<CompositeLit> |
             ref<FunctionLit> | ref<ArrayLit> | ref<LiteralValue> |
             ref<Identifier> | ref<ComptimeCall> | ref<SizeofExpr> |
             (lit<"("> + ref<Expression> + lit<")">)> {};

  // An argument, which `mut` or `shared` may hand over for writing.
  struct Argument
      : rule<create<ast::PrefixExpr>(
                 assign<&ast::PrefixExpr::op>(kw<"mut"> | kw<"shared">) +
                 assign<&ast::PrefixExpr::operand>(ref<Expression>))  //
             | ref<Expression>> {};
  static constexpr auto ArgumentList =
      some(append<&ast::CallExpr::args>(ref<Argument>), lit<",">);
  // Fields of a trailing struct literal, one per line or after a comma.
  struct FieldArgument
      : rule<create<ast::FieldArgument>(
            assign<&ast::FieldArgument::name>(ref<ID>) + lit<":"> +
            assign<&ast::FieldArgument::value>(ref<Expression>))> {};
  static constexpr auto FieldList = some(
      append<&ast::CallExpr::args>(ref<FieldArgument>), lit<","> | gap::line);
  static constexpr auto PositionalList =
      (assign<&ast::CallExpr::typeArg>(ref<TypeLit>) +
       option(lit<","> + ArgumentList)) |
      ArgumentList;
  template <auto List>
  static constexpr auto ArgumentsOf =
      lit<"("> + option(List) + option(lit<",">) + lit<")">;
  static constexpr auto Arguments =
      ArgumentsOf<(PositionalList + option(lit<","> + FieldList)) | FieldList>;

  // A call that V runs at compile time, such as `$embed_file('a.png')`.
  struct ComptimeName
      : rule<create<ast::Ident>(assign<&ast::Ident::name>(
            kw<"$tmpl"> | kw<"$env"> | kw<"$embed_file"> | kw<"$pkgconfig"> |
            kw<"$compile_error"> | kw<"$compile_warn"> | kw<"$d"> | kw<"$res"> |
            ((kw<"$vweb"> | kw<"$veb">)+lit<"."> + kw<"html">)))> {};
  struct ComptimeCall : rule<create<ast::CallExpr>(
                            assign<&ast::CallExpr::callee>(ref<ComptimeName>) +
                            ArgumentsOf<PositionalList>)> {};

  struct STRING_ESCAPE : terminal<StrEscape> {};
  // A one-byte pattern lets the literal suffixes '.', '(' and '$' take
  // precedence without a long text token swallowing a short interpolation.
  struct STRING_PUNCT : terminal<cr<".$(">> {};
  template <auto Quote>
  struct STRING_TEXT : terminal<some(!Quote + !cr<R"(.$(\\)"> + any)> {};
  template <auto Quote>
  struct StringText : rule<some(ref<STRING_TEXT<Quote>> | ref<STRING_PUNCT> |
                                ref<STRING_ESCAPE>)> {};
  template <auto Quote>
  struct MaybeStringText : rule<option(ref<StringText<Quote>>)> {};

  // V's scanner treats a keyword as a short name only immediately before
  // the closing quote. Selectors may have trivia after their adjacent dot.
  template <auto Quote>
  struct ShortName
      : rule<((!Reserved) | &(ref<IdentifierToken> + gap::none + Quote)) +
             ref<IdentifierToken>> {};
  template <auto Quote>
  struct ShortIdentifier
      : rule<assign<&ast::Ident::name>(ref<ShortName<Quote>>)> {};
  template <auto Quote>
  static constexpr auto ShortSelector =
      nest<ast::SelectorExpr, &ast::SelectorExpr::object>(skip(
          ignore<WS>, hide<SL_COMMENT, ML_COMMENT>,
          lit<"."> + assign<&ast::SelectorExpr::field>(ref<ShortName<Quote>>)));
  static constexpr auto ShortCall = nest<ast::CallExpr, &ast::CallExpr::callee>(
      skip(ignore<WS>, hide<SL_COMMENT, ML_COMMENT>,
           ArgumentsOf<PositionalList>));
  template <auto Quote>
  struct ShortExpression;
  template <auto Quote>
  struct ShortSelected
      : rule<(ref<ShortExpression<Quote>> + ShortSelector<Quote>) |
             ref<ShortIdentifier<Quote>>> {};
  template <auto Quote>
  struct ShortExpression : rule<(ref<ShortSelected<Quote>> + ShortCall) |
                                ref<ShortSelected<Quote>>> {};
  template <auto Quote>
  struct ShortInterpolation
      : rule<lit<"$", cr<"_a-zA-Z">> +
             assign<&ast::StringInterpolation::expression>(
                 ref<ShortExpression<Quote>>)> {};

  struct FORMAT_CODE : terminal<cr<"_a-zA-Z"> + !cr<"_a-zA-Z0-9">> {};
  struct InterpolationFormat
      : rule<create<ast::InterpolationFormat>(
            lit<":"> +
            option(
                assign<&ast::InterpolationFormat::sign>(lit<"+"> | lit<"-">)) +
            option(assign<&ast::InterpolationFormat::number>(ref<FLOAT_LIT> |
                                                             ref<INT_LIT>)) +
            option(
                assign<&ast::InterpolationFormat::code>(ref<FORMAT_CODE>)))> {};
  // The native parser constructs an empty StringLiteral for `${}`.
  struct EmptyInterpolationExpr : rule<create<ast::StringLit>(&lit<"}">)> {};
  struct ClosedInterpolation
      : rule<skip(
            ignore<WS>, hide<SL_COMMENT, ML_COMMENT>,
            create<ast::StringInterpolation>(
                flag<&ast::StringInterpolation::braced>(lit<"${">) +
                assign<&ast::StringInterpolation::expression>(
                    ref<EmptyInterpolationExpr> | ref<Expression>) +
                option(assign<&ast::StringInterpolation::format>(
                    ref<InterpolationFormat>)) +
                flag<&ast::StringInterpolation::hasClosingBrace>(lit<"}">)))> {
  };

  static constexpr auto empty_text = []() -> std::string_view { return {}; };
  template <auto Quote>
  static constexpr auto FinalInterpolation = skip(
      ignore<WS>, hide<SL_COMMENT, ML_COMMENT>,
      append<&ast::InterpolatedString::interpolations>(
          create<ast::StringInterpolation>(
              flag<&ast::StringInterpolation::braced>(lit<"${">) +
              assign<&ast::StringInterpolation::expression>(ref<Expression>) +
              option(assign<&ast::StringInterpolation::format>(
                  ref<InterpolationFormat>)) +
              gap::none + &Quote)) +
          append<&ast::InterpolatedString::texts>(as<empty_text>(Quote)));
  template <auto Quote>
  struct QuotedInterpolation
      : rule<create<ast::InterpolatedString>(
            tight(Quote +
                  append<&ast::InterpolatedString::texts>(
                      ref<MaybeStringText<Quote>>) +
                  many(append<&ast::InterpolatedString::interpolations>(
                           ref<ClosedInterpolation> |
                           ref<ShortInterpolation<Quote>>) +
                       append<&ast::InterpolatedString::texts>(
                           ref<MaybeStringText<Quote>>)) +
                  (Quote | FinalInterpolation<Quote>)))> {};
  struct InterpolatedStringLiteral : rule<ref<QuotedInterpolation<lit<"'">>> |
                                          ref<QuotedInterpolation<lit<"\"">>>> {
  };

  static constexpr auto OpRange = lit<"..", !lit<".">>;
  // `i`, or a slice `lo..hi` with either bound left out.
  static constexpr auto HighBound =
      OpRange + option(assign<&ast::RangeExpr::high>(ref<Expression>));
  struct IndexPart
      : rule<create<ast::RangeExpr>(HighBound)  //
             |
             (ref<Expression> +
              option(nest<ast::RangeExpr, &ast::RangeExpr::low>(HighBound)))> {
  };

  static constexpr auto IndexOpen =
      flag<&ast::IndexExpr::isGated>(lit<"#[">) | lit<"[">;

  // Postfix chain, `nest<>` growing it around what came before: a selector
  // reading `.name` also covers a package-qualified name and a
  // method-expression, and a call reading `Arguments` also covers a type
  // conversion for a named type.
  struct PrimaryExpr
      : rule<ref<Operand> +
             many(nest<ast::OrExpr, &ast::OrExpr::operand>(
                      kw<"or"> + assign<&ast::OrExpr::handler>(ref<Block>)) |
                  nest<ast::SelectorExpr, &ast::SelectorExpr::object>(
                      lit<"."> + assign<&ast::SelectorExpr::field>(ref<ID>))  //
                  | nest<ast::IndexExpr, &ast::IndexExpr::array>(
                        IndexOpen +
                        assign<&ast::IndexExpr::index>(ref<IndexPart>) +
                        lit<"]">)  //
                  | nest<ast::CallExpr, &ast::CallExpr::callee>(Arguments))> {};

  static constexpr auto OpUnary =
      lit<"-"> | lit<"!"> | lit<"~"> | lit<"*"> | lit<"&">;

  // Native V precedence tiers for the supported operator subset.
  static constexpr auto OpMul = lit<"<<"> | lit<">>>"> | lit<">>"> | lit<"&"> |
                                lit<"*"> | lit<"/"> | lit<"%">;
  static constexpr auto OpAdd = lit<"+"> | lit<"-"> | lit<"|"> | lit<"^">;
  static constexpr auto OpRel =
      lit<"=="> | lit<"!="> | lit<"<="> | lit<">="> | lit<"<"> | lit<">">;
  // The native scanner distinguishes logical && from & followed by prefix &.
  static constexpr auto OpLogAnd =
      lit<"&&", s | lit<"!"> | lit<"\x85"> | lit<"\xA0">>;
  static constexpr auto OpMembership = kw<"in"> | kw<"!in">;
  static constexpr auto OpLogOr = lit<"||">;

  // Prefix operators bind tighter than every binary level.
  struct Comparison : infix<PrimaryExpr, ast::BinaryExpr,
                            levels(prefix<ast::PrefixExpr>(OpUnary),
                                   left(OpMul), left(OpAdd), left(OpRel))> {};
  // What follows `in`: `a in list`, or a range as in `a in 0 .. 3`.
  struct Members
      : rule<(ref<Comparison> + !OpRange) |
             create<ast::RangeExpr>(
                 assign<&ast::RangeExpr::low>(ref<Comparison>) + OpRange +
                 assign<&ast::RangeExpr::high>(ref<Comparison>))> {};
  struct Membership
      : rule<create<ast::BinaryExpr>(
                 assign<&ast::BinaryExpr::left>(ref<Membership>) +
                 assign<&ast::BinaryExpr::op>(OpMembership) +
                 assign<&ast::BinaryExpr::right>(ref<Members>))  //
             | ref<Comparison>> {};
  struct Expression
      : infix<Membership, ast::BinaryExpr, left(OpLogAnd | OpLogOr)> {};

  // -- Statements ----

  struct ExprStmt : rule<assign<&ast::ExprStmt::value>(ref<Expression>)> {};

  struct IncDecStmt
      : rule<create<ast::IncDecStmt>(
            assign<&ast::IncDecStmt::operand>(ref<Expression>) +
            assign<&ast::IncDecStmt::op>(lit<"++"> | lit<"--">))> {};

  static constexpr auto AssignOp = lit<"<<="> | lit<">>>="> | lit<">>="> |
                                   lit<"+="> | lit<"-="> | lit<"*="> |
                                   lit<"/="> | lit<"%="> | lit<"&="> |
                                   lit<"^="> | lit<"|="> | lit<"=">;
  struct AssignStmt : rule<create<ast::AssignStmt>(
                          ExpressionListFor<&ast::AssignStmt::targets> +
                          assign<&ast::AssignStmt::op>(AssignOp) +
                          ExpressionListFor<&ast::AssignStmt::values>)> {};

  struct SimpleStmt : rule<ref<AssignStmt> | ref<IncDecStmt> | ref<ExprStmt>> {
  };

  struct ReturnStmt
      : rule<create<ast::ReturnStmt>(
            kw<"return"> + (ExpressionListFor<&ast::ReturnStmt::values> |
                            &(lit<"}"> | (ref<ID> + lit<":", !lit<"=">>))))> {};
  struct BreakStmt
      : rule<create<ast::BreakStmt>(
            kw<"break"> +
            option(!gap::line + assign<&ast::BreakStmt::label>(ref<ID>)))> {};
  struct ContinueStmt
      : rule<create<ast::ContinueStmt>(
            kw<"continue"> +
            option(!gap::line + assign<&ast::ContinueStmt::label>(ref<ID>)))> {
  };

  struct DeferStmt
      : rule<create<ast::DeferStmt>(
            kw<"defer"> + assign<&ast::DeferStmt::body>(ref<Block>))> {};

  // `unsafe {}` around statements; around one expression it is a value.
  struct UnsafeStmt
      : rule<create<ast::UnsafeStmt>(
            kw<"unsafe"> + assign<&ast::UnsafeStmt::body>(ref<Block>))> {};

  struct IfStmt : rule<create<ast::IfStmt>(
                      kw<"if"> + assign<&ast::IfStmt::cond>(ref<Expression>) +
                      assign<&ast::IfStmt::thenBranch>(ref<Block>) +
                      option(kw<"else"> + assign<&ast::IfStmt::elseBranch>(
                                              ref<IfStmt> | ref<Block>)))> {};

  struct Iterable
      : rule<ref<Expression> +
             option(nest<ast::RangeExpr, &ast::RangeExpr::low>(
                 lit<".."> + assign<&ast::RangeExpr::high>(ref<Expression>)))> {
  };
  // `for` names each variable with one token: `for x in xs`, `for i, x in xs`.
  struct ForVariable
      : rule<ref<Identifier> | ref<StringLiteral> | ref<RuneLiteral> |
             ref<IntegerLiteral> | ref<FloatingLiteral> | ref<BoolLiteral> |
             ref<NoneLiteral> | ref<NilLiteral>> {};
  static constexpr auto ForNames =
      ref<ID> + option(lit<","> + ref<ID>) + kw<"in">;
  // The classic three-part form's init also admits a `:=` declaration:
  // the idiomatic `for i := 0; i < n; i++` needs it.
  struct ForStmt
      : rule<create<ast::ForStmt>(
                 kw<"for"> +
                 some(append<&ast::ForStmt::inTargets>(ref<ForVariable>),
                      lit<",">) +
                 kw<"in"> + assign<&ast::ForStmt::inIterable>(ref<Iterable>) +
                 assign<&ast::ForStmt::body>(ref<Block>))  //
             | create<ast::ForStmt>(
                   kw<"for"> + !ForNames +
                   option(assign<&ast::ForStmt::init>(ref<PlainVarDecl> |
                                                      ref<SimpleStmt>)) +
                   flag<&ast::ForStmt::isForClause>(lit<";">) +
                   option(assign<&ast::ForStmt::cond>(ref<Expression>)) +
                   lit<";"> +
                   option(assign<&ast::ForStmt::post>(ref<SimpleStmt>)) +
                   assign<&ast::ForStmt::body>(ref<Block>))  //
             | create<ast::ForStmt>(
                   kw<"for"> + !ForNames +
                   option(assign<&ast::ForStmt::cond>(ref<Expression>)) +
                   assign<&ast::ForStmt::body>(ref<Block>))> {};

  // -- Declarations ----

  struct ConstSpec : rule<create<ast::ConstSpec>(
                         assign<&ast::ConstSpec::name>(ref<ID>) + lit<"="> +
                         assign<&ast::ConstSpec::value>(ref<Expression>))> {};

  struct ConstDecl
      : rule<create<ast::ConstDecl>(
            many(AttributesFor<&ast::ConstDecl::attributes>) +
            option(flag<&ast::ConstDecl::isPub>(kw<"pub">)) + kw<"const"> +
            ((lit<"("> +
              many(append<&ast::ConstDecl::specs>(ref<ConstSpec>) +
                   (Eos | &lit<")">)) +
              lit<")">) |
             append<&ast::ConstDecl::specs>(ref<ConstSpec>)))> {};
  static constexpr auto VariableBody = IdentifierListFor<&ast::VarDecl::names> +
                                       lit<":="> +
                                       ExpressionListFor<&ast::VarDecl::values>;
  struct VarDecl
      : rule<create<ast::VarDecl>(option(flag<&ast::VarDecl::mut>(kw<"mut">)) +
                                  VariableBody)> {};
  struct PlainVarDecl : rule<create<ast::VarDecl>(VariableBody)> {};

  // A field (named, or anonymous -- an embedded type alone), or a `pub:` /
  // `mut:` / `pub mut:` visibility marker: `type == nullptr` tells the
  // marker forms apart from a real field.
  struct FieldDecl
      : rule<create<ast::FieldDecl>(
                 append<&ast::FieldDecl::names>(ref<ID>) + !gap::line +
                 assign<&ast::FieldDecl::type>(ref<Type>) +
                 option(lit<"="> + assign<&ast::FieldDecl::defaultValue>(
                                       ref<Expression>)) +
                 option(!gap::line +
                        AttributesFor<&ast::FieldDecl::attributes>))  //
             | create<ast::FieldDecl>(assign<&ast::FieldDecl::type>(
                   ref<NamedType> | ref<QualifiedType>))  //
             | create<ast::FieldDecl>(
                   flag<&ast::FieldDecl::pub>(kw<"pub">) +
                   option(flag<&ast::FieldDecl::mut>(kw<"mut">)) +
                   flag<&ast::FieldDecl::isSection>(lit<":">))  //
             | create<ast::FieldDecl>(
                   flag<&ast::FieldDecl::mut>(kw<"mut">) +
                   flag<&ast::FieldDecl::isSection>(lit<":">))> {};

  struct StructDecl
      : rule<create<ast::StructDecl>(
            many(AttributesFor<&ast::StructDecl::attributes>) +
            option(flag<&ast::StructDecl::isPub>(kw<"pub">)) + kw<"struct"> +
            assign<&ast::StructDecl::name>(ref<ID>) +
            option(TypeParamsFor<&ast::StructDecl::typeParams>) + lit<"{"> +
            many(append<&ast::StructDecl::fields>(ref<FieldDecl>) + Eos) +
            lit<"}">)> {};

  struct EnumMember
      : rule<assign<&ast::EnumMember::name>(ref<ID>) +
             option(lit<"="> +
                    assign<&ast::EnumMember::value>(ref<Expression>)) +
             option(!gap::line + AttributesFor<&ast::EnumMember::attributes>)> {
  };
  struct EnumDecl
      : rule<many(AttributesFor<&ast::EnumDecl::attributes>) +
             option(flag<&ast::EnumDecl::isPub>(kw<"pub">)) + kw<"enum"> +
             assign<&ast::EnumDecl::name>(ref<ID>) + lit<"{"> +
             many(append<&ast::EnumDecl::members>(ref<EnumMember>) +
                  option(lit<",">)) +
             lit<"}">> {};
  struct InterfaceDecl
      : rule<create<ast::InterfaceDecl>(
            many(AttributesFor<&ast::InterfaceDecl::attributes>) +
            option(flag<&ast::InterfaceDecl::isPub>(kw<"pub">)) +
            assign<&ast::InterfaceDecl::type>(ref<InterfaceType>))> {};

  static constexpr auto FunctionEnd =
      (assign<&ast::FunctionDecl::signature>(ref<NamedSignature>) +
       (assign<&ast::FunctionDecl::body>(ref<Block>) | !lit<"{">)) |
      (assign<&ast::FunctionDecl::signature>(ref<UnnamedSignature>) +
       !lit<"{">);
  struct FunctionDecl
      : rule<create<ast::FunctionDecl>(
            many(AttributesFor<&ast::FunctionDecl::attributes>) +
            option(flag<&ast::FunctionDecl::isPub>(kw<"pub">)) + kw<"fn"> +
            option(lit<"("> +
                   append<&ast::FunctionDecl::receiver>(ref<NamedParam>) +
                   lit<")">) +
            assign<&ast::FunctionDecl::name>(ref<ID>) +
            option(TypeParamsFor<&ast::FunctionDecl::typeParams>) +
            FunctionEnd)> {};

  struct TypeDecl
      : rule<create<ast::TypeDecl>(
            many(AttributesFor<&ast::TypeDecl::attributes>) +
            option(flag<&ast::TypeDecl::isPub>(kw<"pub">)) + kw<"type"> +
            assign<&ast::TypeDecl::name>(ref<ID>) +
            option(TypeParamsFor<&ast::TypeDecl::typeParams>) + lit<"="> +
            some(append<&ast::TypeDecl::variants>(ref<Type>), lit<"|">))> {};

  struct TopLevelDecl
      : rule<ref<EnumDecl> | ref<ConstDecl> | ref<StructDecl> |
             ref<InterfaceDecl> | ref<FunctionDecl> | ref<TypeDecl>> {};

  struct Statement
      : rule<ref<EnumDecl> | ref<VarDecl> | ref<StructDecl> | ref<IfStmt> |
             ref<SimpleStmt> | ref<ReturnStmt> | ref<BreakStmt> |
             ref<ContinueStmt> | ref<DeferStmt> | ref<Block> | ref<ForStmt> |
             ref<LabelStmt> | ref<UnsafeStmt>> {};

  struct LabelStmt : rule<create<ast::LabelStmt>(
                         assign<&ast::LabelStmt::name>(ref<ID>) + lit<":"> +
                         assign<&ast::LabelStmt::body>(ref<ForStmt>))> {};
  struct Block
      : rule<create<ast::Block>(
            lit<"{"> + many(append<&ast::Block::stmts>(ref<Statement>) + Eos) +
            lit<"}">)> {};

  // A statement of a script, after the declarations. The script starts with a
  // variable declaration.
  struct ScriptStatement
      : rule<ref<VarDecl> | ref<IfStmt> | ref<SimpleStmt> | ref<Block> |
             ref<ForStmt> | ref<LabelStmt> | ref<DeferStmt> | ref<UnsafeStmt>> {
  };

  struct ModuleClause
      : rule<create<ast::ModuleClause>(
            many(AttributesFor<&ast::ModuleClause::attributes>) + kw<"module"> +
            assign<&ast::ModuleClause::name>(ref<ID>))> {};

  struct ImportPath
      : rule<as<std::string_view>(some(ref<ID>, lit<".">) | ref<STRING_LIT>)> {
  };
  struct ImportSpec
      : rule<create<ast::ImportSpec>(
            kw<"import"> + assign<&ast::ImportSpec::path>(ref<ImportPath>) +
            option(kw<"as"> + assign<&ast::ImportSpec::alias>(ref<ID>)) +
            option(lit<"{"> +
                   some(append<&ast::ImportSpec::symbols>(ref<ID>), lit<",">) +
                   option(lit<",">) + lit<"}">))> {};

  struct SourceFile
      : rule<create<ast::SourceFile>(
            option(assign<&ast::SourceFile::module>(ref<ModuleClause>) + Eos) +
            many(append<&ast::SourceFile::imports>(ref<ImportSpec>) + Eos) +
            many(append<&ast::SourceFile::decls>(ref<TopLevelDecl>) + Eos) +
            option(append<&ast::SourceFile::decls>(ref<VarDecl>) + Eos +
                   many(append<&ast::SourceFile::decls>(ref<ScriptStatement>) +
                        Eos)))> {};

  using entry = SourceFile;
  using ignored = WS;
  using hidden = list<SL_COMMENT, ML_COMMENT>;
};

}  // namespace v
