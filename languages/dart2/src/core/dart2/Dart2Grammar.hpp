// The dart2 language: its grammar.
#pragma once

#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "dart2/ast.hpp"

namespace dart2 {

inline constexpr auto drop_first = [](std::string_view t) {
  return t.substr(1);
};

struct Dart2 : cursiv::GrammarSpec {
  // Dart identifiers are ASCII only, but include `$`.
  static constexpr auto word_boundary = cr<"a-zA-Z0-9_$">;

  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct SL_COMMENT : terminal<lit<"//"> + many(cr<R"(^\r\n)">)> {};
  struct ML_COMMENT
      : terminal<lit<"/*"> +
                 many(ref<ML_COMMENT> | (!lit<"/*"> + !lit<"*/"> + any)) +
                 lit<"*/">> {};

  struct ID : terminal<cr<"a-zA-Z_$"> + many(cr<"a-zA-Z0-9_$">)> {};

  // -- keywords ----
  struct K_ABSTRACT : terminal<kw<"abstract">> {};
  struct K_AS : terminal<kw<"as">> {};
  struct K_ASSERT : terminal<kw<"assert">> {};
  struct K_ASYNC : terminal<kw<"async">> {};
  struct K_AWAIT : terminal<kw<"await">> {};
  struct K_BREAK : terminal<kw<"break">> {};
  struct K_CASE : terminal<kw<"case">> {};
  struct K_CATCH : terminal<kw<"catch">> {};
  struct K_CLASS : terminal<kw<"class">> {};
  struct K_CONST : terminal<kw<"const">> {};
  struct K_CONTINUE : terminal<kw<"continue">> {};
  struct K_COVARIANT : terminal<kw<"covariant">> {};
  struct K_DEFAULT : terminal<kw<"default">> {};
  struct K_DEFERRED : terminal<kw<"deferred">> {};
  struct K_DO : terminal<kw<"do">> {};
  struct K_ELSE : terminal<kw<"else">> {};
  struct K_ENUM : terminal<kw<"enum">> {};
  struct K_EXPORT : terminal<kw<"export">> {};
  struct K_EXTENDS : terminal<kw<"extends">> {};
  struct K_EXTENSION : terminal<kw<"extension">> {};
  struct K_EXTERNAL : terminal<kw<"external">> {};
  struct K_FACTORY : terminal<kw<"factory">> {};
  struct K_FALSE : terminal<kw<"false">> {};
  struct K_FINAL : terminal<kw<"final">> {};
  struct K_FINALLY : terminal<kw<"finally">> {};
  struct K_FOR : terminal<kw<"for">> {};
  struct K_FUNCTION : terminal<kw<"Function">> {};
  struct K_GET : terminal<kw<"get">> {};
  struct K_HIDE : terminal<kw<"hide">> {};
  struct K_IF : terminal<kw<"if">> {};
  struct K_IMPLEMENTS : terminal<kw<"implements">> {};
  struct K_IMPORT : terminal<kw<"import">> {};
  struct K_IN : terminal<kw<"in">> {};
  struct K_INTERFACE : terminal<kw<"interface">> {};
  struct K_IS : terminal<kw<"is">> {};
  struct K_LATE : terminal<kw<"late">> {};
  struct K_LIBRARY : terminal<kw<"library">> {};
  struct K_MIXIN : terminal<kw<"mixin">> {};
  struct K_NATIVE : terminal<kw<"native">> {};
  struct K_NEW : terminal<kw<"new">> {};
  struct K_NULL : terminal<kw<"null">> {};
  struct K_OF : terminal<kw<"of">> {};
  struct K_ON : terminal<kw<"on">> {};
  struct K_OPERATOR : terminal<kw<"operator">> {};
  struct K_PART : terminal<kw<"part">> {};
  struct K_REQUIRED : terminal<kw<"required">> {};
  struct K_RETHROW : terminal<kw<"rethrow">> {};
  struct K_RETURN : terminal<kw<"return">> {};
  struct K_SET : terminal<kw<"set">> {};
  struct K_SHOW : terminal<kw<"show">> {};
  struct K_STATIC : terminal<kw<"static">> {};
  struct K_SUPER : terminal<kw<"super">> {};
  struct K_SWITCH : terminal<kw<"switch">> {};
  struct K_SYNC : terminal<kw<"sync">> {};
  struct K_THIS : terminal<kw<"this">> {};
  struct K_THROW : terminal<kw<"throw">> {};
  struct K_TRUE : terminal<kw<"true">> {};
  struct K_TRY : terminal<kw<"try">> {};
  struct K_TYPEDEF : terminal<kw<"typedef">> {};
  struct K_VAR : terminal<kw<"var">> {};
  struct K_VOID : terminal<kw<"void">> {};
  struct K_WHILE : terminal<kw<"while">> {};
  struct K_WITH : terminal<kw<"with">> {};
  struct K_YIELD : terminal<kw<"yield">> {};

  struct IdentName
      : rule<ref<ID> | ref<K_ABSTRACT> | ref<K_AS> | ref<K_COVARIANT> |
             ref<K_DEFERRED> | ref<K_EXPORT> | ref<K_EXTERNAL> |
             ref<K_EXTENSION> | ref<K_FACTORY> | ref<K_GET> |
             ref<K_IMPLEMENTS> | ref<K_IMPORT> | ref<K_INTERFACE> |
             ref<K_LATE> | ref<K_LIBRARY> | ref<K_MIXIN> | ref<K_OPERATOR> |
             ref<K_PART> | ref<K_REQUIRED> | ref<K_SET> | ref<K_STATIC> |
             ref<K_TYPEDEF> | ref<K_ASYNC> | ref<K_AWAIT> | ref<K_YIELD> |
             ref<K_SYNC> | ref<K_ON> | ref<K_OF> | ref<K_HIDE> | ref<K_SHOW> |
             ref<K_NATIVE> | ref<K_FUNCTION>> {};
  struct TypeIdentName : rule<ref<IdentName>> {};

  // -- metadata ----
  struct Type_;
  struct Arguments;
  struct MetadataItem
      : rule<lit<"@"> +
             ((assign<&ast::Metadata::qualifier>(ref<IdentName>) + lit<"."> +
               assign<&ast::Metadata::name>(ref<IdentName>))  //
              | assign<&ast::Metadata::name>(ref<IdentName>)) +
             option(lit<"<"> +
                    some(append<&ast::Metadata::typeArguments>(ref<Type_>),
                         lit<",">) +
                    lit<">">) +
             option(lit<"."> +
                    assign<&ast::Metadata::constructorName>(ref<IdentName>)) +
             option(assign<&ast::Metadata::args>(ref<Arguments>))> {};

  // -- numbers ----
  static constexpr auto EXPONENT = cr<"eE"> + option(cr<"+-">) + some(d);
  struct NUMBER
      : terminal<(some(d) + option(lit<"."> + some(d)) + option(EXPONENT)) |
                 (lit<"."> + some(d) + option(EXPONENT))> {};
  struct HEX_NUMBER : terminal<(lit<"0x"> | lit<"0X">)+some(cr<"0-9a-fA-F">)> {
  };

  // -- strings ---- Text tokens include whitespace, so string content never
  // depends on the language's whitespace skipper. Raw literals are opaque.
  static constexpr auto EscapeHex = cr<"0-9a-fA-F">;
  static constexpr auto EscapeSeq =
      lit<"\\"> + ((lit<"x"> + repeat<2>(EscapeHex)) |
                   (lit<"u"> + (repeat<4>(EscapeHex) |
                                (lit<"{"> +
                                 ((option(lit<"0">) + repeat<1, 5>(EscapeHex)) |
                                  (lit<"10"> + repeat<4>(EscapeHex))) +
                                 lit<"}">))) |
                   cr<R"(^xu\r\n)">);
  static constexpr auto BareNameStart = cr<"a-zA-Z_">;
  static constexpr auto LiteralDollar = lit<"$", !(lit<"{"> | BareNameStart)>;
  struct DQText
      : terminal<some(EscapeSeq | LiteralDollar | cr<R"(^"\\$\r\n)">)> {};
  struct SQText
      : terminal<some(EscapeSeq | LiteralDollar | cr<R"(^'\\$\r\n)">)> {};
  struct DQ3Text : terminal<some(EscapeSeq | LiteralDollar | cr<R"(^"\\$)">)> {
  };
  struct SQ3Text : terminal<some(EscapeSeq | LiteralDollar | cr<R"(^'\\$)">)> {
  };
  struct DQ3Quotes : terminal<lit<"\"\""> | lit<"\"">> {};
  struct SQ3Quotes : terminal<lit<"''"> | lit<"'">> {};
  struct InterpolatedName
      : terminal<as<drop_first>(lit<"$"> + BareNameStart + many(w))> {};
  static constexpr auto strip_raw1 = [](std::string_view t) {
    return t.substr(2, t.size() - 3);
  };
  static constexpr auto strip_raw3 = [](std::string_view t) {
    return t.substr(4, t.size() - 7);
  };

  struct RawDQ3String
      : terminal<as<strip_raw3>(through(lit<"r\"\"\"">, lit<"\"\"\"">))> {};
  struct RawSQ3String
      : terminal<as<strip_raw3>(through(lit<"r'''">, lit<"'''">))> {};
  struct RawDQString : terminal<as<strip_raw1>(
                           lit<"r\""> + many(cr<R"(^"\r\n)">) + lit<"\"">)> {};
  struct RawSQString
      : terminal<as<strip_raw1>(lit<"r'"> + many(cr<R"(^'\r\n)">) + lit<"'">)> {
  };

  struct Expression;
  struct AssignExpression;
  struct UnaryExpression;
  struct Statement;
  struct BlockStmt;
  struct TypeNotVoid;
  struct Element_;
  struct ParamList;

  struct Interpolation
      : rule<skip(ignore<WS>, hide<SL_COMMENT, ML_COMMENT>,
                  lit<"${"> + ref<Expression> + lit<"}">) |
             assign<&ast::Ident::name>(ref<InterpolatedName>)> {};
  template <class Text, class... Extra>
  static constexpr auto StringPieces = many(append<&ast::StringLit::parts>(
      (ref<Text> | ... | ref<Extra>) | ref<Interpolation>));

  // The opening delimiter belongs to the region: trivia before the first
  // element is read by the caller, while all string content is kept verbatim.
  struct DQStringLit : rule<create<ast::StringLit>(tight(
                           lit<"\""> + StringPieces<DQText> + lit<"\"">))> {};
  struct SQStringLit : rule<create<ast::StringLit>(
                           tight(lit<"'"> + StringPieces<SQText> + lit<"'">))> {
  };
  struct DQ3StringLit
      : rule<tight(flag<&ast::StringLit::multiline>(lit<"\"\"\"">) +
                   StringPieces<DQ3Text, DQ3Quotes> + lit<"\"\"\"">)> {};
  struct SQ3StringLit
      : rule<tight(flag<&ast::StringLit::multiline>(lit<"'''">) +
                   StringPieces<SQ3Text, SQ3Quotes> + lit<"'''">)> {};
  struct RawDQStringLit
      : rule<flag<&ast::StringLit::raw>(
            append<&ast::StringLit::parts>(ref<RawDQString>))> {};
  struct RawSQStringLit
      : rule<flag<&ast::StringLit::raw>(
            append<&ast::StringLit::parts>(ref<RawSQString>))> {};
  struct RawDQ3StringLit
      : rule<flag<&ast::StringLit::raw>(flag<&ast::StringLit::multiline>(
            append<&ast::StringLit::parts>(ref<RawDQ3String>)))> {};
  struct RawSQ3StringLit
      : rule<flag<&ast::StringLit::raw>(flag<&ast::StringLit::multiline>(
            append<&ast::StringLit::parts>(ref<RawSQ3String>)))> {};

  struct SingleStringLiteral
      : rule<ref<RawDQ3StringLit> | ref<RawSQ3StringLit> | ref<DQ3StringLit> |
             ref<SQ3StringLit> | ref<RawDQStringLit> | ref<RawSQStringLit> |
             ref<DQStringLit> | ref<SQStringLit>> {};

  struct StringLiteral
      : rule<append<&ast::AdjacentStrings::parts>(ref<SingleStringLiteral>) +
             many(append<&ast::AdjacentStrings::parts>(
                 ref<SingleStringLiteral>))> {};

  // A single URI keeps its existing concrete StringLit node.
  struct UriLiteral
      : rule<(append<&ast::AdjacentStrings::parts>(ref<SingleStringLiteral>) +
              some(append<&ast::AdjacentStrings::parts>(
                  ref<SingleStringLiteral>))) |
             ref<SingleStringLiteral>> {};

  struct SymbolName
      : rule<(lit<"["> + lit<"]"> + option(lit<"=">)) |
             (lit<">"> + lit<">"> + option(lit<">">)) | (lit<">"> + lit<"=">) |
             lit<"<<"> | lit<"=="> | lit<"<="> | lit<"~/"> | cr<"+*/%<>&^|~-"> |
             ((ref<IdentName> | ref<K_VOID>)+many(lit<"."> + ref<IdentName>))> {
  };
  struct SymbolToken : rule<lit<"#"> + ref<SymbolName>> {};
  struct SymbolLiteral : rule<assign<&ast::SymbolLit::text>(ref<SymbolToken>)> {
  };

  // -- types ----
  struct TypeParam
      : rule<assign<&ast::TypeParam::name>(ref<IdentName>) +
             option(ref<K_EXTENDS> +
                    assign<&ast::TypeParam::bound>(ref<TypeNotVoid>))> {};

  // Each host class owns its own `typeParameters`: a shared rule writing a
  // fixed member would create a second, independent node of that class
  // wherever it is referenced, on top of the one its caller already builds.
  static constexpr auto TypeParamsOfSeg =
      lit<"<"> +
      some(append<&ast::FunctionTypeSeg::typeParameters>(ref<TypeParam>),
           lit<",">) +
      lit<">">;
  static constexpr auto TypeParamsOfSuffix =
      lit<"<"> +
      some(append<&ast::FunctionTypedSuffix::typeParameters>(ref<TypeParam>),
           lit<",">) +
      lit<">">;

  struct ParamType
      : rule<assign<&ast::ParamType::type>(ref<Type_>) +
             option(assign<&ast::ParamType::name>(ref<IdentName>))> {};

  struct NamedParamType
      : rule<option(flag<&ast::ParamType::required>(ref<K_REQUIRED>)) +
             assign<&ast::ParamType::type>(ref<Type_>) +
             assign<&ast::ParamType::name>(ref<IdentName>)> {};

  static constexpr auto OptionalParamTypes =
      (lit<"["> +
       some(append<&ast::ParamTypeList::optionalPositional>(ref<ParamType>),
            lit<",">, trailing) +
       lit<"]">) |
      (lit<"{"> +
       some(append<&ast::ParamTypeList::named>(ref<NamedParamType>), lit<",">,
            trailing) +
       lit<"}">);

  struct ParamTypeList
      : rule<lit<"("> +
             option(
                 (some(append<&ast::ParamTypeList::positional>(ref<ParamType>),
                       lit<",">) +
                  option(lit<","> + option(OptionalParamTypes))) |
                 OptionalParamTypes) +
             lit<")">> {};

  struct FunctionTypeSeg
      : rule<ref<K_FUNCTION> + option(TypeParamsOfSeg) +
             assign<&ast::FunctionTypeSeg::params>(ref<ParamTypeList>) +
             option(flag<&ast::FunctionTypeSeg::nullable>(lit<"?">))> {};

  // The return type ahead of `Function(...)` may itself be `void`, unlike a
  // plain `TypeNotVoid` position.
  struct FunctionType
      : rule<option(assign<&ast::FunctionType::returnType>(
                 ref<TypeNotVoid> |
                 create<ast::NamedType>(
                     assign<&ast::NamedType::name>(ref<K_VOID>)))) +
             some(append<&ast::FunctionType::segments>(ref<FunctionTypeSeg>))> {
  };

  // `Function` alone, with no parameter list -- the top function type.
  struct BareFunctionType
      : rule<assign<&ast::NamedType::name>(ref<K_FUNCTION>) +
             option(flag<&ast::NamedType::nullable>(lit<"?">))> {};

  struct NamedType
      : rule<((assign<&ast::NamedType::qualifier>(ref<TypeIdentName>) +
               lit<"."> + assign<&ast::NamedType::name>(ref<TypeIdentName>))  //
              | assign<&ast::NamedType::name>(ref<TypeIdentName>)) +
             option(lit<"<"> +
                    some(append<&ast::NamedType::typeArguments>(ref<Type_>),
                         lit<",">) +
                    lit<">">) +
             option(flag<&ast::NamedType::nullable>(lit<"?">))> {};

  // The function-type reading is tried first: with no return type and no
  // `Function` ahead it fails immediately and falls through.
  struct TypeNotVoid
      : rule<ref<FunctionType> | ref<BareFunctionType> | ref<NamedType>> {};

  struct Type_
      : rule<assign<&ast::NamedType::name>(ref<K_VOID>) | ref<TypeNotVoid>> {};

  // -- formal parameters ----
  struct FunctionTypedSuffix
      : rule<option(TypeParamsOfSuffix) +
             assign<&ast::FunctionTypedSuffix::params>(ref<ParamList>) +
             option(flag<&ast::FunctionTypedSuffix::nullable>(lit<"?">))> {};

  struct DefaultParam
      : rule<create<ast::Param>(
            many(append<&ast::Param::annotations>(ref<MetadataItem>)) +
            option(flag<&ast::Param::isRequired>(ref<K_REQUIRED>)) +
            option(flag<&ast::Param::isCovariant>(ref<K_COVARIANT>)) +
            option(flag<&ast::Param::isFinal>(ref<K_FINAL>) |
                   flag<&ast::Param::isVar>(ref<K_VAR>)) +
            option(assign<&ast::Param::type>(ref<Type_>)) +
            option((flag<&ast::Param::isThis>(ref<K_THIS>) |
                    flag<&ast::Param::isSuper>(ref<K_SUPER>)) +
                   lit<".">) +
            assign<&ast::Param::name>(ref<IdentName>) +
            option(
                assign<&ast::Param::functionSuffix>(ref<FunctionTypedSuffix>)) +
            option((lit<"="> | lit<":">)+assign<&ast::Param::defaultValue>(
                ref<Expression>)))> {};

  static constexpr auto OptionalParams =
      (lit<"["> +
       some(append<&ast::ParamList::optionalPositional>(ref<DefaultParam>),
            lit<",">, trailing) +
       lit<"]">) |
      (lit<"{"> +
       some(append<&ast::ParamList::named>(ref<DefaultParam>), lit<",">,
            trailing) +
       lit<"}">);

  struct ParamList
      : rule<lit<"("> +
             option(
                 (some(append<&ast::ParamList::positional>(ref<DefaultParam>),
                       lit<",">) +
                  option(lit<","> + option(OptionalParams))) |
                 OptionalParams) +
             lit<")">> {};
  // -- primary / postfix expressions ----
  struct IdentExpr : rule<assign<&ast::Ident::name>(ref<IdentName>)> {};
  struct ThisExpr_ : rule<create<ast::ThisExpr>(ref<K_THIS>)> {};
  struct SuperExpr_ : rule<create<ast::SuperExpr>(ref<K_SUPER>)> {};
  struct NullLit_ : rule<create<ast::NullLit> + ref<K_NULL>> {};
  struct BoolLit_
      : rule<create<ast::BoolLit>(flag<&ast::BoolLit::value>(ref<K_TRUE>) |
                                  ref<K_FALSE>)> {};
  struct NumberLit_
      : rule<assign<&ast::NumberLit::text>(ref<NUMBER> | ref<HEX_NUMBER>)> {};

  struct ListLit_
      : rule<option(flag<&ast::ListLit::isConst>(ref<K_CONST>)) +
             option(lit<"<"> +
                    some(append<&ast::ListLit::typeArguments>(ref<Type_>),
                         lit<",">) +
                    lit<">">) +
             lit<"["> +
             many(append<&ast::ListLit::elements>(ref<Element_>), lit<",">,
                  trailing) +
             lit<"]">> {};

  struct SetOrMapLit_
      : rule<option(flag<&ast::SetOrMapLit::isConst>(ref<K_CONST>)) +
             option(lit<"<"> +
                    some(append<&ast::SetOrMapLit::typeArguments>(ref<Type_>),
                         lit<",">) +
                    lit<">">) +
             lit<"{"> +
             many(append<&ast::SetOrMapLit::elements>(ref<Element_>), lit<",">,
                  trailing) +
             lit<"}">> {};

  struct Literal_ : rule<ref<NullLit_> | ref<BoolLit_> | ref<NumberLit_> |
                         ref<StringLiteral> | ref<SymbolLiteral> |
                         ref<ListLit_> | ref<SetOrMapLit_>> {};

  struct ExprElement_
      : rule<assign<&ast::ExprElement::value>(ref<Expression>)> {};
  struct MapElement_
      : rule<assign<&ast::MapElement::key>(ref<Expression>) + lit<":"> +
             assign<&ast::MapElement::value>(ref<Expression>)> {};
  struct SpreadElement_
      : rule<create<ast::SpreadElement>(
            (flag<&ast::SpreadElement::nullAware>(lit<"...?">) |
             lit<"...", !lit<"?">>)+assign<&ast::SpreadElement::
                                               value>(ref<Expression>))> {};
  struct IfElement_;
  struct ForElement_;
  struct Element_
      : rule<ref<IfElement_> | ref<ForElement_> | ref<SpreadElement_> |
             ref<MapElement_> | ref<ExprElement_>> {};
  struct IfElement_
      : rule<ref<K_IF> + lit<"("> +
             assign<&ast::IfElement::cond>(ref<Expression>) + lit<")"> +
             assign<&ast::IfElement::thenElement>(ref<Element_>) +
             option(ref<K_ELSE> +
                    assign<&ast::IfElement::elseElement>(ref<Element_>))> {};

  struct ForParts;
  struct ForElement_
      : rule<option(flag<&ast::ForElement::isAwait>(ref<K_AWAIT>)) +
             ref<K_FOR> + lit<"("> +
             assign<&ast::ForElement::parts>(ref<ForParts>) + lit<")"> +
             assign<&ast::ForElement::body>(ref<Element_>)> {};

  struct ConstructorRef
      : rule<((assign<&ast::ConstructorRef::qualifier>(ref<TypeIdentName>) +
               lit<"."> +
               assign<&ast::ConstructorRef::typeName>(ref<TypeIdentName>))  //
              | assign<&ast::ConstructorRef::typeName>(ref<TypeIdentName>)) +
             option(
                 lit<"<"> +
                 some(append<&ast::ConstructorRef::typeArguments>(ref<Type_>),
                      lit<",">) +
                 lit<">">) +
             option(lit<"."> + assign<&ast::ConstructorRef::constructorName>(
                                   ref<IdentName>))> {};

  struct PositionalArgument
      : rule<assign<&ast::Argument::value>(ref<Expression>)> {};
  struct NamedArgument
      : rule<assign<&ast::Argument::name>(ref<IdentName>) + lit<":"> +
             assign<&ast::Argument::value>(ref<Expression>)> {};

  struct Arguments
      : rule<lit<"("> +
             many(append<&ast::ArgumentList::items>(ref<NamedArgument> |
                                                    ref<PositionalArgument>),
                  lit<",">, trailing) +
             lit<")">> {};

  struct NewExpr_
      : rule<ref<K_NEW> + assign<&ast::NewExpr::ctor>(ref<ConstructorRef>) +
             assign<&ast::NewExpr::args>(ref<Arguments>)> {};

  struct ConstObjectExpr_
      : rule<flag<&ast::NewExpr::isConst>(ref<K_CONST>) +
             assign<&ast::NewExpr::ctor>(ref<ConstructorRef>) +
             assign<&ast::NewExpr::args>(ref<Arguments>)> {};

  struct ConstructorInvocationExpr_
      : rule<((assign<&ast::ConstructorInvocationExpr::qualifier>(
                   ref<TypeIdentName>) +
               lit<"."> +
               assign<&ast::ConstructorInvocationExpr::typeName>(
                   ref<TypeIdentName>))  //
              | assign<&ast::ConstructorInvocationExpr::typeName>(
                    ref<TypeIdentName>)) +
             lit<"<"> +
             some(append<&ast::ConstructorInvocationExpr::typeArguments>(
                      ref<Type_>),
                  lit<",">) +
             lit<">"> + lit<"."> +
             assign<&ast::ConstructorInvocationExpr::constructorName>(
                 ref<IdentName>) +
             assign<&ast::ConstructorInvocationExpr::args>(ref<Arguments>)> {};

  static constexpr auto FormalParameterPart_ =
      option(lit<"<"> +
             some(append<&ast::FunctionExpr::typeParameters>(ref<TypeParam>),
                  lit<",">) +
             lit<">">) +
      assign<&ast::FunctionExpr::params>(ref<ParamList>);

  // The `=>` form is an expression, never an operand: its body reads to the
  // end of the expression.
  struct FunctionExpr_
      : rule<FormalParameterPart_ +
             option(flag<&ast::FunctionExpr::isAsync>(ref<K_ASYNC>)) +
             lit<"=>"> +
             assign<&ast::FunctionExpr::bodyExpr>(ref<Expression>)> {};

  struct FunctionPrimary_
      : rule<FormalParameterPart_ +
             option(
                 (flag<&ast::FunctionExpr::isAsync>(ref<K_ASYNC>) +
                  option(flag<&ast::FunctionExpr::isGenerator>(lit<"*">)))  //
                 | (flag<&ast::FunctionExpr::isSync>(ref<K_SYNC>) +
                    flag<&ast::FunctionExpr::isGenerator>(lit<"*">))) +
             assign<&ast::FunctionExpr::bodyBlock>(ref<BlockStmt>)> {};

  struct ParenExpr : rule<lit<"("> + ref<Expression> + lit<")">> {};

  struct PrimaryExpression
      : rule<ref<ThisExpr_> | ref<FunctionPrimary_> | ref<Literal_> |
             ref<NewExpr_> | ref<ConstObjectExpr_> |
             ref<ConstructorInvocationExpr_> | ref<IdentExpr> |
             ref<ParenExpr>> {};

  static constexpr auto TypeArguments =
      lit<"<"> +
      some(append<&ast::GenericExpr::typeArguments>(ref<Type_>), lit<",">) +
      lit<">">;
  // Without a call, only these tokens tell type arguments from comparisons.
  static constexpr auto AfterTypeArguments =
      &(lit<")"> | lit<"]"> | lit<"}"> | lit<";"> | lit<":"> | lit<","> |
        lit<"."> | lit<"=="> | lit<"!=">);
  static constexpr auto SelectorTail =
      nest<&ast::MemberExpr::object>(
          (flag<&ast::MemberExpr::nullAware>(lit<"?.">) |
           lit<".">)+assign<&ast::MemberExpr::property>(ref<IdentName> |
                                                        ref<K_NEW>))  //
      | nest<&ast::IndexExpr::object>(
            (flag<&ast::IndexExpr::nullAware>(lit<"?[">) |
             lit<"[">)+assign<&ast::IndexExpr::index>(ref<Expression>) +
            lit<"]">)  //
      | nest<&ast::CallExpr::callee>(
            option(TypeArguments) +
            assign<&ast::CallExpr::args>(ref<Arguments>))  //
      | nest<&ast::TypeApplyExpr::expression>(TypeArguments +
                                              AfterTypeArguments) |
      nest<&ast::NullAssertExpr::operand>(lit<"!">);

  struct PostfixExpression
      : rule<(ref<PrimaryExpression> | ref<SuperExpr_>)+many(SelectorTail) +
             option(nest<&ast::PostfixExpr::operand>(
                 assign<&ast::PostfixExpr::op>(lit<"++"> | lit<"--">)))> {};

  struct AwaitExpr_ : rule<ref<K_AWAIT> + assign<&ast::AwaitExpr::operand>(
                                              ref<UnaryExpression>)> {};

  struct UnaryExpression
      : rule<(assign<&ast::PrefixExpr::op>(lit<"-", !cr<"-=">>) +
              assign<&ast::PrefixExpr::operand>(ref<UnaryExpression>))  //
             | (assign<&ast::PrefixExpr::op>(lit<"!", !lit<"=">>) +
                assign<&ast::PrefixExpr::operand>(ref<UnaryExpression>))  //
             | (assign<&ast::PrefixExpr::op>(lit<"~", !lit<"/">>) +
                assign<&ast::PrefixExpr::operand>(ref<UnaryExpression>))  //
             | (assign<&ast::PrefixExpr::op>(lit<"++"> | lit<"--">) +
                assign<&ast::PrefixExpr::operand>(ref<PostfixExpression>))  //
             | ref<AwaitExpr_>                                              //
             | ref<PostfixExpression>> {};

  // -- binary ladder below relational/equality ----
  static constexpr auto ShiftOp_ =
      lit<">>>"> | lit<">>"> | lit<"<<", !lit<"=">>;

  struct BitwiseOrLevel
      : infix<UnaryExpression, ast::BinaryExpr,
              levels(left(lit<"*", !lit<"=">> | lit<"/", !lit<"=">> |
                          lit<"~/", !lit<"=">> | lit<"%", !lit<"=">>),
                     left(lit<"+", !cr<"+=">> | lit<"-", !cr<"-=">>),
                     left(ShiftOp_), left(lit<"&", !cr<"&=">>),
                     left(lit<"^", !lit<"=">>), left(lit<"|", !cr<"|=">>))> {};

  struct GeOp : rule<lit<">"> + lit<"=">> {};

  struct TypeTest_
      : rule<assign<&ast::IsTest::operand>(ref<BitwiseOrLevel>) + ref<K_IS> +
             option(flag<&ast::IsTest::negated>(lit<"!">)) +
             assign<&ast::IsTest::type>(ref<TypeNotVoid>)> {};
  struct TypeCast_
      : rule<assign<&ast::AsExpr::operand>(ref<BitwiseOrLevel>) + ref<K_AS> +
             assign<&ast::AsExpr::type>(ref<TypeNotVoid>)> {};
  struct RelationalOp_
      : rule<assign<&ast::BinaryExpr::left>(ref<BitwiseOrLevel>) +
             assign<&ast::BinaryExpr::op>(ref<GeOp> | lit<">"> | lit<"<="> |
                                          lit<"<">) +
             assign<&ast::BinaryExpr::right>(ref<BitwiseOrLevel>)> {};

  // `f(a<b, c>(d))` is a generic call: a reading without a comparison wins.
  struct RelationalExpression : rule<ref<BitwiseOrLevel> | ref<TypeTest_> |
                                     ref<TypeCast_> | ref<RelationalOp_>> {};

  struct EqualityExpression
      : rule<(assign<&ast::BinaryExpr::left>(ref<RelationalExpression>) +
              assign<&ast::BinaryExpr::op>(lit<"=="> | lit<"!=">) +
              assign<&ast::BinaryExpr::right>(ref<RelationalExpression>))  //
             | ref<RelationalExpression>> {};

  struct IfNullOrLower : infix<EqualityExpression, ast::BinaryExpr,
                               levels(left(lit<"&&">), left(lit<"||">),
                                      left(lit<"??", !lit<"=">>))> {};

  struct ConditionalExpression
      : rule<(assign<&ast::ConditionalExpr::cond>(ref<IfNullOrLower>) +
              lit<"?", !cr<".?">> +
              assign<&ast::ConditionalExpr::thenValue>(ref<AssignExpression>) +
              lit<":"> +
              assign<&ast::ConditionalExpr::elseValue>(
                  ref<AssignExpression>))  //
             | ref<IfNullOrLower>> {};

  struct AssignOp_
      : rule<lit<">>>="> | lit<">>="> | lit<"=", !cr<"=>">> | lit<"*="> |
             lit<"/="> | lit<"~/="> | lit<"%="> | lit<"+="> | lit<"-="> |
             lit<"<<="> | lit<"&="> | lit<"^="> | lit<"|="> |
             lit<"?"
                 "?=">> {};

  struct AssignExpression
      : rule<(assign<&ast::AssignExpr::target>(ref<PostfixExpression>) +
              assign<&ast::AssignExpr::op>(ref<AssignOp_>) +
              assign<&ast::AssignExpr::value>(ref<AssignExpression>))  //
             | ref<FunctionExpr_> | ref<ConditionalExpression> |
             (ref<K_THROW> +
              assign<&ast::ThrowExpr::value>(ref<AssignExpression>))> {};

  // A cascade's steps (`..foo`, `[i]`, calls...) hang off an implicit
  // receiver that this AST does not spell out: each step is its own small
  // node instead of reusing MemberExpr/IndexExpr/CallExpr, which all expect
  // a real operand.
  static constexpr auto CascadeFirstStep =
      create<ast::CascadeIndexStep>(
          lit<"["> + assign<&ast::CascadeIndexStep::index>(ref<Expression>) +
          lit<"]">)  //
      | create<ast::CascadeMemberStep>(
            assign<&ast::CascadeMemberStep::property>(ref<IdentName>));

  static constexpr auto CascadeTailStep =
      create<ast::CascadeMemberStep>(
          lit<"."> +
          assign<&ast::CascadeMemberStep::property>(ref<IdentName>))  //
      | create<ast::CascadeIndexStep>(
            lit<"["> + assign<&ast::CascadeIndexStep::index>(ref<Expression>) +
            lit<"]">)  //
      |
      create<ast::CascadeCallStep>(
          option(lit<"<"> +
                 some(append<&ast::CascadeCallStep::typeArguments>(ref<Type_>),
                      lit<",">) +
                 lit<">">) +
          assign<&ast::CascadeCallStep::args>(ref<Arguments>))  //
      | create<ast::CascadeNullAssertStep>(lit<"!">);

  struct CascadeSection_
      : rule<append<&ast::CascadeSection::steps>(CascadeFirstStep) +
             many(append<&ast::CascadeSection::steps>(CascadeTailStep)) +
             option(assign<
                    &ast::CascadeSection::assignment>(create<ast::AssignExpr>(
                 assign<&ast::AssignExpr::op>(ref<AssignOp_>) +
                 assign<&ast::AssignExpr::value>(ref<AssignExpression>))))> {};

  struct Expression
      : rule<create<ast::AssignExpr>(
                 assign<&ast::AssignExpr::target>(ref<PostfixExpression>) +
                 assign<&ast::AssignExpr::op>(ref<AssignOp_>) +
                 assign<&ast::AssignExpr::value>(ref<Expression>)) |
             ref<AssignExpression> |
             create<ast::CascadeExpr>(
                 assign<&ast::CascadeExpr::target>(ref<ConditionalExpression>) +
                 (flag<&ast::CascadeExpr::nullAware>(lit<"?..">)  //
                  | lit<"..">)+append<&ast::CascadeExpr::
                                          sections>(ref<CascadeSection_>) +
                 many(lit<".."> + append<&ast::CascadeExpr::sections>(
                                      ref<CascadeSection_>))) |
             create<ast::ThrowExpr>(
                 ref<K_THROW> +
                 assign<&ast::ThrowExpr::value>(ref<Expression>))> {};

  // -- statements ----
  struct Label : rule<assign<&ast::Label::name>(ref<IdentName>) + lit<":">> {};

  struct VarBindingInit : rule<assign<&ast::VarBinding::name>(ref<IdentName>) +
                               option(lit<"="> + assign<&ast::VarBinding::init>(
                                                     ref<Expression>))> {};

  static constexpr auto VariableBindings =
      option(flag<&ast::VarSpec::isLate>(ref<K_LATE>)) +
      (((flag<&ast::VarSpec::isFinal>(ref<K_FINAL>) |
         flag<&ast::VarSpec::isConst>(ref<K_CONST>)) +
        option(assign<&ast::VarSpec::type>(ref<Type_>))) |
       flag<&ast::VarSpec::isVar>(ref<K_VAR>) |
       assign<&ast::VarSpec::type>(ref<Type_>)) +
      some(append<&ast::VarSpec::vars>(ref<VarBindingInit>), lit<",">);

  struct LocalVarSpec_ : rule<VariableBindings> {};

  struct VarDeclStmt_
      : rule<many(append<&ast::VarDeclStmt::annotations>(ref<MetadataItem>)) +
             assign<&ast::VarDeclStmt::spec>(ref<LocalVarSpec_>) + lit<";">> {};

  struct AssertStmt_ : rule<ref<K_ASSERT> + lit<"("> +
                            assign<&ast::AssertStmt::cond>(ref<Expression>) +
                            option(lit<","> + assign<&ast::AssertStmt::message>(
                                                  ref<Expression>)) +
                            option(lit<",">) + lit<")"> + lit<";">> {};

  struct ForClassicParts_
      : rule<(assign<&ast::ForClassicParts::init>(ref<VarDeclStmt_>)  //
              | (option(
                     assign<&ast::ForClassicParts::initExpr>(ref<Expression>)) +
                 lit<";">)) +
             option(assign<&ast::ForClassicParts::cond>(ref<Expression>)) +
             lit<";"> +
             many(append<&ast::ForClassicParts::update>(ref<Expression>),
                  lit<",">)> {};

  struct ForInParts_
      : rule<(option(flag<&ast::ForInParts::isFinal>(ref<K_FINAL>) |
                     flag<&ast::ForInParts::isVar>(ref<K_VAR>) |
                     flag<&ast::ForInParts::isConst>(ref<K_CONST>)) +
              option(assign<&ast::ForInParts::type>(ref<TypeNotVoid>)) +
              assign<&ast::ForInParts::name>(ref<IdentName>)) +
             ref<K_IN> + assign<&ast::ForInParts::iterable>(ref<Expression>)> {
  };

  struct ForParts : rule<ref<ForInParts_> | ref<ForClassicParts_>> {};

  struct BlockStmt
      : rule<lit<"{"> +
             many(append<&ast::BlockStmt::statements>(ref<Statement>)) +
             lit<"}">> {};

  struct FunctionDeclStmt_
      : rule<many(append<&ast::FunctionDeclStmt::annotations>(
                 ref<MetadataItem>)) +
             option(assign<&ast::FunctionDeclStmt::returnType>(ref<Type_>)) +
             assign<&ast::FunctionDeclStmt::name>(ref<IdentName>) +
             assign<&ast::FunctionDeclStmt::function>(
                 (ref<FunctionExpr_> + lit<";">) | ref<FunctionPrimary_>)> {};

  struct ExprStmt_
      : rule<option(assign<&ast::ExprStmt::value>(ref<Expression>)) +
             lit<";">> {};

  struct ForStmt_
      : rule<option(flag<&ast::ForStmt::isAwait>(ref<K_AWAIT>)) + ref<K_FOR> +
             lit<"("> + assign<&ast::ForStmt::parts>(ref<ForParts>) + lit<")"> +
             assign<&ast::ForStmt::body>(ref<Statement>)> {};

  struct WhileStmt_
      : rule<ref<K_WHILE> + lit<"("> +
             assign<&ast::WhileStmt::cond>(ref<Expression>) + lit<")"> +
             assign<&ast::WhileStmt::body>(ref<Statement>)> {};

  struct DoStmt_ : rule<ref<K_DO> + assign<&ast::DoStmt::body>(ref<Statement>) +
                        ref<K_WHILE> + lit<"("> +
                        assign<&ast::DoStmt::cond>(ref<Expression>) + lit<")"> +
                        lit<";">> {};

  struct SwitchCase_
      : rule<many(append<&ast::SwitchCase::labels>(ref<Label>)) +
             ((ref<K_CASE> + assign<&ast::SwitchCase::value>(ref<Expression>) +
               lit<":">)  //
              | (ref<K_DEFAULT> + lit<":">)) +
             many(append<&ast::SwitchCase::body>(ref<Statement>))> {};

  struct SwitchStmt_
      : rule<ref<K_SWITCH> + lit<"("> +
             assign<&ast::SwitchStmt::value>(ref<Expression>) + lit<")"> +
             lit<"{"> +
             many(append<&ast::SwitchStmt::cases>(ref<SwitchCase_>)) +
             lit<"}">> {};

  struct IfStmt_ : rule<ref<K_IF> + lit<"("> +
                        assign<&ast::IfStmt::cond>(ref<Expression>) + lit<")"> +
                        assign<&ast::IfStmt::thenBranch>(ref<Statement>) +
                        option(ref<K_ELSE> + assign<&ast::IfStmt::elseBranch>(
                                                 ref<Statement>))> {};

  struct RethrowStmt_
      : rule<create<ast::RethrowStmt> + ref<K_RETHROW> + lit<";">> {};

  struct CatchClause_
      : rule<((ref<K_CATCH> + lit<"("> +
               assign<&ast::CatchClause::exceptionName>(ref<IdentName>) +
               option(lit<","> + assign<&ast::CatchClause::stackTraceName>(
                                     ref<IdentName>)) +
               lit<")">)  //
              |
              (ref<K_ON> + assign<&ast::CatchClause::onType>(ref<TypeNotVoid>) +
               option(
                   ref<K_CATCH> + lit<"("> +
                   assign<&ast::CatchClause::exceptionName>(ref<IdentName>) +
                   option(lit<","> + assign<&ast::CatchClause::stackTraceName>(
                                         ref<IdentName>)) +
                   lit<")">))) +
             assign<&ast::CatchClause::body>(ref<BlockStmt>)> {};

  struct TryStmt_
      : rule<ref<K_TRY> + assign<&ast::TryStmt::body>(ref<BlockStmt>) +
             ((some(append<&ast::TryStmt::catches>(ref<CatchClause_>)) +
               option(ref<K_FINALLY> +
                      assign<&ast::TryStmt::finallyBlock>(ref<BlockStmt>)))  //
              | (ref<K_FINALLY> +
                 assign<&ast::TryStmt::finallyBlock>(ref<BlockStmt>)))> {};

  struct BreakStmt_
      : rule<ref<K_BREAK> +
             option(assign<&ast::BreakStmt::label>(ref<IdentName>)) +
             lit<";">> {};
  struct ContinueStmt_
      : rule<ref<K_CONTINUE> +
             option(assign<&ast::ContinueStmt::label>(ref<IdentName>)) +
             lit<";">> {};
  struct ReturnStmt_
      : rule<ref<K_RETURN> +
             option(assign<&ast::ReturnStmt::value>(ref<Expression>)) +
             lit<";">> {};
  struct YieldStmt_
      : rule<ref<K_YIELD> + option(flag<&ast::YieldStmt::isEach>(lit<"*">)) +
             assign<&ast::YieldStmt::value>(ref<Expression>) + lit<";">> {};

  // The statements no top-level declaration also reads.
  struct ExecStatement
      : rule<ref<BlockStmt> | ref<ForStmt_> | ref<WhileStmt_> | ref<DoStmt_> |
             ref<SwitchStmt_> | ref<IfStmt_> | ref<RethrowStmt_> |
             ref<TryStmt_> | ref<BreakStmt_> | ref<ContinueStmt_> |
             ref<ReturnStmt_> | ref<YieldStmt_> | ref<ExprStmt_> |
             ref<AssertStmt_>> {};

  struct NonLabelledStatement
      : rule<ref<VarDeclStmt_> | ref<ExecStatement> | ref<FunctionDeclStmt_>> {
  };

  // At the start of a statement, `{` opens a block, never a set or a map, and
  // `is` is an operator: nothing else begins with them.
  static constexpr auto NotABlock = !(lit<"{"> | ref<K_IS>);

  static constexpr auto Labelled = create<ast::LabelledStmt>(
      some(append<&ast::LabelledStmt::labels>(ref<Label>)) +
      assign<&ast::LabelledStmt::body>(
          ref<BlockStmt> | (NotABlock + ref<NonLabelledStatement>)));

  struct Statement
      : rule<ref<BlockStmt> |
             (NotABlock + (Labelled | ref<NonLabelledStatement>))> {};

  // A document that is one declaration is a library, never a bare statement.
  struct EntryStatement : rule<Labelled | ref<ExecStatement>> {};

  // -- directives ----
  struct Combinator
      : rule<(flag<&ast::Combinator::isHide>(ref<K_HIDE>) | ref<K_SHOW>)+some(
            append<&ast::Combinator::names>(ref<IdentName>), lit<",">)> {};

  struct ConfigurationUri_
      : rule<ref<K_IF> + lit<"("> +
             some(append<&ast::ConfiguredUri::testName>(ref<IdentName>),
                  lit<".">) +
             option(lit<"=="> +
                    assign<&ast::ConfiguredUri::testValue>(ref<UriLiteral>)) +
             lit<")"> + assign<&ast::ConfiguredUri::uri>(ref<UriLiteral>)> {};

  struct ImportDirective_
      : rule<many(append<&ast::ImportDirective::annotations>(
                 ref<MetadataItem>)) +
             ref<K_IMPORT> +
             assign<&ast::ImportDirective::uri>(ref<UriLiteral>) +
             many(append<&ast::ImportDirective::configurations>(
                 ref<ConfigurationUri_>)) +
             option(option(flag<&ast::ImportDirective::isDeferred>(
                        ref<K_DEFERRED>)) +
                    ref<K_AS> +
                    assign<&ast::ImportDirective::asName>(ref<IdentName>)) +
             many(append<&ast::ImportDirective::combinators>(ref<Combinator>)) +
             lit<";">> {};

  struct ExportDirective_
      : rule<many(append<&ast::ExportDirective::annotations>(
                 ref<MetadataItem>)) +
             ref<K_EXPORT> +
             assign<&ast::ExportDirective::uri>(ref<UriLiteral>) +
             many(append<&ast::ExportDirective::configurations>(
                 ref<ConfigurationUri_>)) +
             many(append<&ast::ExportDirective::combinators>(ref<Combinator>)) +
             lit<";">> {};

  struct PartDirective_
      : rule<many(append<&ast::PartDirective::annotations>(ref<MetadataItem>)) +
             ref<K_PART> + assign<&ast::PartDirective::uri>(ref<UriLiteral>) +
             lit<";">> {};

  struct PartOfDirective_
      : rule<many(append<&ast::PartOfDirective::annotations>(
                 ref<MetadataItem>)) +
             ref<K_PART> + ref<K_OF> +
             ((some(append<&ast::PartOfDirective::nameParts>(ref<IdentName>),
                    lit<".">))  //
              | assign<&ast::PartOfDirective::uri>(ref<UriLiteral>)) +
             lit<";">> {};

  struct LibraryName_
      : rule<many(append<&ast::LibraryName::annotations>(ref<MetadataItem>)) +
             ref<K_LIBRARY> +
             many(append<&ast::LibraryName::parts>(ref<IdentName>), lit<".">) +
             lit<";">> {};

  // -- class members ----
  struct FieldSpec_
      : rule<option(flag<&ast::VarSpec::isExternal>(ref<K_EXTERNAL>)) +
             option(flag<&ast::VarSpec::isStatic>(ref<K_STATIC>)) +
             option(flag<&ast::VarSpec::isCovariant>(ref<K_COVARIANT>)) +
             VariableBindings> {};

  static constexpr auto FieldDecl_ = create<ast::FieldDecl>(
      assign<&ast::FieldDecl::spec>(ref<FieldSpec_>) + lit<";">);

  struct FieldInitializer_
      : rule<option(ref<K_THIS> + lit<".">) +
             assign<&ast::FieldInitializer::name>(ref<IdentName>) + lit<"="> +
             assign<&ast::FieldInitializer::value>(ref<Expression>)> {};

  struct SuperInitializer_
      : rule<ref<K_SUPER> +
             option(lit<"."> + assign<&ast::SuperInitializer::constructorName>(
                                   ref<IdentName>)) +
             assign<&ast::SuperInitializer::args>(ref<Arguments>)> {};

  struct AssertInitializer_
      : rule<ref<K_ASSERT> + lit<"("> +
             assign<&ast::AssertInitializer::cond>(ref<Expression>) +
             option(lit<","> +
                    assign<&ast::AssertInitializer::message>(ref<Expression>)) +
             option(lit<",">) + lit<")">> {};

  struct InitializerEntry
      : rule<ref<SuperInitializer_> | ref<FieldInitializer_> |
             ref<AssertInitializer_>> {};

  // Merges two constructor forms -- a signature-only one ending in `;`, and
  // one reached with a body via a method signature plus function body --
  // into one production that allows a redirect/initializer list before
  // either body form: an over-acceptance, never a refusal of valid Dart.
  static constexpr auto ConstructorDecl_ = create<ast::ConstructorDecl>(
      option(flag<&ast::ConstructorDecl::isExternal>(ref<K_EXTERNAL>)) +
      option(flag<&ast::ConstructorDecl::isConst>(ref<K_CONST>)) +
      assign<&ast::ConstructorDecl::className>(ref<TypeIdentName>) +
      option(lit<"."> + assign<&ast::ConstructorDecl::name>(ref<IdentName>)) +
      assign<&ast::ConstructorDecl::params>(ref<ParamList>) +
      option(lit<":"> +
             (assign<&ast::ConstructorDecl::redirect>(create<ast::Redirection>(
                  ref<K_THIS> +
                  option(lit<"."> + assign<&ast::Redirection::constructorName>(
                                        ref<IdentName>)) +
                  assign<&ast::Redirection::args>(ref<Arguments>)))  //
              | (some(append<&ast::ConstructorDecl::initializers>(
                          ref<InitializerEntry>),
                      lit<",">)))) +
      (lit<";">  //
       | (lit<"=>"> + assign<&ast::ConstructorDecl::bodyExpr>(ref<Expression>) +
          lit<";">)  //
       | assign<&ast::ConstructorDecl::body>(ref<BlockStmt>)));

  static constexpr auto FactoryConstructor_ = create<ast::ConstructorDecl>(
      option(flag<&ast::ConstructorDecl::isExternal>(ref<K_EXTERNAL>)) +
      option(flag<&ast::ConstructorDecl::isConst>(ref<K_CONST>)) +
      flag<&ast::ConstructorDecl::isFactory>(ref<K_FACTORY>) +
      assign<&ast::ConstructorDecl::className>(ref<TypeIdentName>) +
      option(lit<"."> + assign<&ast::ConstructorDecl::name>(ref<IdentName>)) +
      assign<&ast::ConstructorDecl::params>(ref<ParamList>) +
      (lit<";">  //
       | (lit<"="> +
          assign<&ast::ConstructorDecl::factoryRedirect>(ref<ConstructorRef>) +
          lit<";">)  //
       | (lit<"=>"> + assign<&ast::ConstructorDecl::bodyExpr>(ref<Expression>) +
          lit<";">)  //
       | assign<&ast::ConstructorDecl::body>(ref<BlockStmt>)));

  // Each snippet below writes into the same class its caller creates: a
  // separate `rule<>` here would count as a second, independent head of
  // that class (see the `TypeParamsOf*` note above), so these stay plain
  // `static constexpr auto` bodies, spliced in rather than `ref<>`'d.
  static constexpr auto MethodBody_ =
      (flag<&ast::MethodDecl::isNative>(ref<K_NATIVE>) +
       option(assign<&ast::MethodDecl::nativeName>(ref<SingleStringLiteral>)) +
       lit<";">)  //
      | (option(flag<&ast::MethodDecl::isAsync>(ref<K_ASYNC>)) + lit<"=>"> +
         assign<&ast::MethodDecl::bodyExpr>(ref<Expression>) + lit<";">)  //
      | (option((flag<&ast::MethodDecl::isAsync>(ref<K_ASYNC>) +
                 option(flag<&ast::MethodDecl::isGenerator>(lit<"*">)))  //
                | (flag<&ast::MethodDecl::isSync>(ref<K_SYNC>) +
                   flag<&ast::MethodDecl::isGenerator>(lit<"*">))) +
         assign<&ast::MethodDecl::body>(ref<BlockStmt>))  //
      | flag<&ast::MethodDecl::isAbstract>(lit<";">);

  static constexpr auto GetterSig_ =
      option(assign<&ast::MethodDecl::returnType>(ref<Type_>)) +
      assign<&ast::MethodDecl::kind>(as<ast::MemberKind::getter>(ref<K_GET>)) +
      assign<&ast::MethodDecl::name>(ref<IdentName>);
  static constexpr auto SetterSig_ =
      option(assign<&ast::MethodDecl::returnType>(ref<Type_>)) +
      assign<&ast::MethodDecl::kind>(as<ast::MemberKind::setter>(ref<K_SET>)) +
      assign<&ast::MethodDecl::name>(ref<IdentName>) +
      assign<&ast::MethodDecl::params>(ref<ParamList>);
  // A multi-token spelling (`[]`, `[]=`, `>=`) needs its own
  // named rule: fed inline to `assign<>`, the same text crashes the
  // generated parser.
  struct IndexOpTok : rule<lit<"["> + lit<"]">> {};
  struct IndexEqOpTok : rule<lit<"["> + lit<"]"> + lit<"=">> {};

  static constexpr auto OperatorSig_ =
      option(assign<&ast::MethodDecl::returnType>(ref<Type_>)) +
      assign<&ast::MethodDecl::kind>(as<ast::MemberKind::op>(ref<K_OPERATOR>)) +
      assign<&ast::MethodDecl::name>(
          lit<"=="> | lit<"~/", !lit<"=">> | lit<"~"> | lit<"*", !lit<"=">> |
          lit<"/", !lit<"=">> | lit<"%", !lit<"=">> | lit<"+", !cr<"+=">> |
          lit<"-", !cr<"-=">> | ShiftOp_ | lit<"&", !cr<"&=">> |
          lit<"^", !lit<"=">> | lit<"|", !cr<"|=">> | ref<GeOp> | lit<">"> |
          lit<"<="> | lit<"<"> | ref<IndexEqOpTok> | ref<IndexOpTok>) +
      assign<&ast::MethodDecl::params>(ref<ParamList>);
  static constexpr auto FunctionSig_ =
      option(assign<&ast::MethodDecl::returnType>(ref<Type_>)) +
      assign<&ast::MethodDecl::name>(ref<IdentName>) +
      option(lit<"<"> +
             some(append<&ast::MethodDecl::typeParameters>(ref<TypeParam>),
                  lit<",">) +
             lit<">">) +
      assign<&ast::MethodDecl::params>(ref<ParamList>);

  static constexpr auto MethodDecl_ = create<ast::MethodDecl>(
      option(flag<&ast::MethodDecl::isExternal>(ref<K_EXTERNAL>)) +
      option(flag<&ast::MethodDecl::isStatic>(ref<K_STATIC>)) +
      (GetterSig_ | SetterSig_ | OperatorSig_ | FunctionSig_) + MethodBody_);

  // The annotation prefix is SPLICED here, not a rule of its own: a named
  // rule that appends and then dispatches is refused as a second head.
  struct MemberDecl
      : rule<many(append<&ast::Member::annotations>(ref<MetadataItem>)) +
             (FactoryConstructor_ | ConstructorDecl_ | FieldDecl_ |
              MethodDecl_)> {};

  static constexpr auto TypeParamsOfClass =
      lit<"<"> +
      some(append<&ast::ClassDecl::typeParameters>(ref<TypeParam>), lit<",">) +
      lit<">">;

  static constexpr auto ClassMixins =
      ref<K_WITH> +
      some(append<&ast::ClassDecl::mixins>(ref<TypeNotVoid>), lit<",">);
  static constexpr auto ClassInterfaces =
      ref<K_IMPLEMENTS> +
      some(append<&ast::ClassDecl::interfaces>(ref<TypeNotVoid>), lit<",">);

  static constexpr auto ClassDecl_ = create<ast::ClassDecl>(
      option(flag<&ast::ClassDecl::isAbstract>(ref<K_ABSTRACT>)) +
      ref<K_CLASS> + assign<&ast::ClassDecl::name>(ref<IdentName>) +
      option(TypeParamsOfClass) +
      ((option(ref<K_EXTENDS> +
               assign<&ast::ClassDecl::superclass>(ref<TypeNotVoid>)) +
        option(ClassMixins) + option(ClassInterfaces) + lit<"{"> +
        many(append<&ast::ClassDecl::members>(ref<MemberDecl>)) + lit<"}">) |
       (lit<"="> + assign<&ast::ClassDecl::mixinApplication>(ref<TypeNotVoid>) +
        ClassMixins + option(ClassInterfaces) + lit<";">)));

  static constexpr auto MixinDecl_ = create<ast::MixinDecl>(
      ref<K_MIXIN> + assign<&ast::MixinDecl::name>(ref<TypeIdentName>) +
      option(lit<"<"> +
             some(append<&ast::MixinDecl::typeParameters>(ref<TypeParam>),
                  lit<",">) +
             lit<">">) +
      option(
          ref<K_ON> +
          some(append<&ast::MixinDecl::onTypes>(ref<TypeNotVoid>), lit<",">)) +
      option(ref<K_IMPLEMENTS> +
             some(append<&ast::MixinDecl::interfaces>(ref<TypeNotVoid>),
                  lit<",">)) +
      lit<"{"> + many(append<&ast::MixinDecl::members>(ref<MemberDecl>)) +
      lit<"}">);

  static constexpr auto ExtensionDecl_ = create<ast::ExtensionDecl>(
      ref<K_EXTENSION> +
      option(assign<&ast::ExtensionDecl::name>(ref<IdentName>)) +
      option(lit<"<"> +
             some(append<&ast::ExtensionDecl::typeParameters>(ref<TypeParam>),
                  lit<",">) +
             lit<">">) +
      ref<K_ON> + assign<&ast::ExtensionDecl::onType>(ref<Type_>) + lit<"{"> +
      many(append<&ast::ExtensionDecl::members>(ref<MemberDecl>)) + lit<"}">);

  struct EnumEntry_
      : rule<many(append<&ast::EnumEntry::annotations>(ref<MetadataItem>)) +
             assign<&ast::EnumEntry::name>(ref<IdentName>) +
             option(lit<"<"> +
                    some(append<&ast::EnumEntry::typeArguments>(ref<Type_>),
                         lit<",">) +
                    lit<">">) +
             option(lit<"."> +
                    assign<&ast::EnumEntry::constructorName>(ref<IdentName>)) +
             option(assign<&ast::EnumEntry::args>(ref<Arguments>))> {};

  static constexpr auto EnumDecl_ = create<ast::EnumDecl>(
      ref<K_ENUM> + assign<&ast::EnumDecl::name>(ref<IdentName>) +
      option(lit<"<"> +
             some(append<&ast::EnumDecl::typeParameters>(ref<TypeParam>),
                  lit<",">) +
             lit<">">) +
      option(ref<K_WITH> +
             some(append<&ast::EnumDecl::mixins>(ref<TypeNotVoid>), lit<",">)) +
      option(ref<K_IMPLEMENTS> +
             some(append<&ast::EnumDecl::interfaces>(ref<TypeNotVoid>),
                  lit<",">)) +
      lit<"{"> +
      many(append<&ast::EnumDecl::entries>(ref<EnumEntry_>), lit<",">,
           trailing) +
      option(lit<";"> +
             many(append<&ast::EnumDecl::members>(ref<MemberDecl>))) +
      lit<"}">);

  static constexpr auto TypedefTypeParams =
      lit<"<"> +
      some(append<&ast::TypedefDecl::typeParameters>(ref<TypeParam>),
           lit<",">) +
      lit<">">;

  static constexpr auto TypedefDecl_ = create<ast::TypedefDecl>(
      ref<K_TYPEDEF> +
      ((assign<&ast::TypedefDecl::name>(ref<TypeIdentName>) +
        option(TypedefTypeParams) + lit<"="> +
        assign<&ast::TypedefDecl::aliasedType>(ref<Type_>) + lit<";">)  //
       |
       (option(assign<&ast::TypedefDecl::functionReturnType>(ref<Type_>)) +
        assign<&ast::TypedefDecl::name>(ref<IdentName>) +
        option(TypedefTypeParams) +
        assign<&ast::TypedefDecl::functionParams>(ref<ParamList>) + lit<";">)));

  struct TopLevelVarSpec_
      : rule<option(flag<&ast::VarSpec::isExternal>(ref<K_EXTERNAL>)) +
             VariableBindings> {};

  static constexpr auto TopLevelVariable_ = create<ast::TopLevelVariable>(
      assign<&ast::TopLevelVariable::spec>(ref<TopLevelVarSpec_>) + lit<";">);

  static constexpr auto TopLevelGetterSig_ =
      option(assign<&ast::TopLevelFunction::returnType>(ref<Type_>)) +
      assign<&ast::TopLevelFunction::kind>(
          as<ast::MemberKind::getter>(ref<K_GET>)) +
      assign<&ast::TopLevelFunction::name>(ref<IdentName>);
  static constexpr auto TopLevelSetterSig_ =
      option(assign<&ast::TopLevelFunction::returnType>(ref<Type_>)) +
      assign<&ast::TopLevelFunction::kind>(
          as<ast::MemberKind::setter>(ref<K_SET>)) +
      assign<&ast::TopLevelFunction::name>(ref<IdentName>) +
      assign<&ast::TopLevelFunction::params>(ref<ParamList>);
  static constexpr auto TopLevelFunctionSig_ =
      option(assign<&ast::TopLevelFunction::returnType>(ref<Type_>)) +
      assign<&ast::TopLevelFunction::name>(ref<IdentName>) +
      option(
          lit<"<"> +
          some(append<&ast::TopLevelFunction::typeParameters>(ref<TypeParam>),
               lit<",">) +
          lit<">">) +
      assign<&ast::TopLevelFunction::params>(ref<ParamList>);

  static constexpr auto TopLevelFunctionBody_ =
      (option(flag<&ast::TopLevelFunction::isAsync>(ref<K_ASYNC>)) + lit<"=>"> +
       assign<&ast::TopLevelFunction::bodyExpr>(ref<Expression>) + lit<";">)  //
      |
      (option((flag<&ast::TopLevelFunction::isAsync>(ref<K_ASYNC>) +
               option(flag<&ast::TopLevelFunction::isGenerator>(lit<"*">)))  //
              | (flag<&ast::TopLevelFunction::isSync>(ref<K_SYNC>) +
                 flag<&ast::TopLevelFunction::isGenerator>(lit<"*">))) +
       assign<&ast::TopLevelFunction::body>(ref<BlockStmt>));

  static constexpr auto TopLevelFunction_ = create<ast::TopLevelFunction>(
      option(flag<&ast::TopLevelFunction::isExternal>(ref<K_EXTERNAL>)) +
      (TopLevelGetterSig_ | TopLevelSetterSig_ | TopLevelFunctionSig_) +
      (lit<";"> | TopLevelFunctionBody_));

  // The annotation prefix is spliced here, as in `MemberDecl`.
  struct TopLevelDecl
      : rule<many(append<&ast::TopLevelDecl::annotations>(ref<MetadataItem>)) +
             (ClassDecl_ | MixinDecl_ | ExtensionDecl_ | EnumDecl_ |
              TypedefDecl_ | TopLevelFunction_ | TopLevelVariable_)> {};

  static constexpr auto LibraryBody =
      option(assign<&ast::CompilationUnit::libraryName>(ref<LibraryName_>)) +
      many(append<&ast::CompilationUnit::imports>(ref<ImportDirective_>) |
           append<&ast::CompilationUnit::exports>(ref<ExportDirective_>)) +
      many(append<&ast::CompilationUnit::parts>(ref<PartDirective_>)) +
      many(append<&ast::CompilationUnit::declarations>(ref<TopLevelDecl>));

  struct ScriptTag : terminal<lit<"#!"> + many(cr<R"(^\r\n)">)> {};

  struct CompilationUnit
      : rule<option(lit<"\xEF\xBB\xBF">) +
             option(assign<&ast::CompilationUnit::scriptTag>(ref<ScriptTag>)) +
             (LibraryBody |
              (assign<&ast::CompilationUnit::partOf>(ref<PartOfDirective_>) +
               many(append<&ast::CompilationUnit::declarations>(
                   ref<TopLevelDecl>))) |
              (!ref<K_PART> +
               assign<&ast::CompilationUnit::exprEntry>(ref<Expression>)) |
              (!ref<K_PART> + assign<&ast::CompilationUnit::stmtEntry>(
                                  ref<EntryStatement>)))> {};

  using entry = CompilationUnit;
  using ignored = WS;
  using hidden = list<SL_COMMENT, ML_COMMENT>;
};

}  // namespace dart2
