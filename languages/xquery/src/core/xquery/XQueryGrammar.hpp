// The xquery language: its grammar. XQuery 4.0 is XPath 4.0's expression
// grammar plus module structure, FLWOR, constructors and Update Facility 1.0.
#pragma once

#include <charconv>
#include <cstdint>
#include <string>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "xquery/StringLiteral.hpp"
#include "xquery/ast.hpp"

namespace xquery {

template <int Base, std::size_t Prefix = 2>
inline constexpr auto radix_integer = [](std::string_view text) {
  using Result = cursiv::ConversionResult<std::int64_t>;
  if (text.size() < Prefix) return Result::err("Expected an integer literal.");
  std::string digits;
  for (char c : text.substr(Prefix))
    if (c != '_') digits.push_back(c);
  std::int64_t value = 0;
  const auto [end, error] = std::from_chars(
      digits.data(), digits.data() + digits.size(), value, Base);
  if (error != std::errc{} || end != digits.data() + digits.size())
    return Result::err("Integer literal is outside the signed 64-bit range.");
  return Result::ok(value);
};

inline constexpr auto strip_hash = [](std::string_view t) {
  return t.empty() ? std::string_view{} : t.substr(1);
};

struct XQuery : cursiv::GrammarSpec {
  // XQuery's NCName ranges are XML's Name production without the colon,
  // which the QName production spells separately.
  static constexpr auto NameStartChar =
      cr<"A-Z_a-zÀ-ÖØ-öø-˿Ͱ-ͽͿ-῿‌-‍⁰-↏Ⰰ-⿯、-퟿豈-﷏ﷰ-"
         "�𐀀-"
         "󯿿">;
  static constexpr auto NameContChar =
      cr<"A-Z_a-zÀ-ÖØ-öø-˿Ͱ-ͽͿ-῿‌-‍⁰-↏Ⰰ-⿯、-퟿豈-﷏ﷰ-�𐀀-󯿿0-9.·̀-"
         "ͯ‿-"
         "⁀-">;

  // A name's own continuation class, not `w`: `for-each` must lex as one
  // name, so `for` guarded by the default `w` boundary would wrongly claim
  // its prefix.
  static constexpr auto word_boundary = NameContChar;

  static constexpr auto XmlSpace = cr<R"( \t\r\n)">;
  static constexpr auto XmlChar =
      cr<"\t\r\n\x20-\uD7FF\uE000-\uFFFD\U00010000-\U0010FFFF">;
  static constexpr auto EntityRef =
      lit<"&lt;"> | lit<"&gt;"> | lit<"&amp;"> | lit<"&quot;"> | lit<"&apos;">;
  static constexpr auto CharRefBody =
      (lit<"&#"> + some(d) + lit<";">) |
      (lit<"&#x"> + some(cr<"a-fA-F0-9">) + lit<";">);
  static constexpr auto BracedUri =
      lit<"Q{"> + many(EntityRef | CharRefBody | (!cr<"{}&"> + XmlChar)) +
      lit<"}">;
  struct WS : terminal<some(XmlSpace)> {};
  struct COMMENT
      : terminal<lit<"(:"> +
                 many(ref<COMMENT> | (!lit<"(:"> + !lit<":)"> + XmlChar)) +
                 lit<":)">> {};

  struct NCName : terminal<NameStartChar + many(NameContChar)> {};
  struct QName
      : terminal<NameStartChar + many(NameContChar) +
                 option(lit<":"> + NameStartChar + many(NameContChar))> {};
  static constexpr auto CheckedName =
      [](std::string_view text) -> cursiv::ConversionResult<std::string_view> {
    if (!valid_character_references(text))
      return cursiv::ConversionResult<std::string_view>::err(
          "Invalid XML character reference.");
    return cursiv::ConversionResult<std::string_view>::ok(text);
  };
  struct URIQualifiedName
      : terminal<as<CheckedName>(
            BracedUri + NameStartChar + many(NameContChar) +
            option(lit<":"> + NameStartChar + many(NameContChar)))> {};
  struct WildcardName : terminal<as<CheckedName>(
                            (NameStartChar + many(NameContChar) + lit<":*">) |
                            (lit<"*:"> + NameStartChar + many(NameContChar)) |
                            (BracedUri + lit<"*">))> {};

  template <auto Digit>
  static constexpr auto digits = Digit + option(many(Digit | lit<"_">) + Digit);
  struct IntegerLiteral : terminal<as<radix_integer<10, 0>>(digits<d>)> {};
  struct HexIntegerLiteral
      : terminal<as<radix_integer<16>>(lit<"0x"> + digits<cr<"a-fA-F0-9">>)> {};
  struct BinaryIntegerLiteral
      : terminal<as<radix_integer<2>>(lit<"0b"> + digits<cr<"01">>)> {};
  static constexpr auto DecimalBody =
      (lit<"."> + digits<d>) | (digits<d> + lit<"."> + option(digits<d>));
  struct DecimalLiteral : terminal<DecimalBody> {};
  struct DoubleLiteral
      : terminal<((lit<"."> + digits<d>) |
                  (digits<d> + option(lit<"."> + option(digits<d>)))) +
                 cr<"eE"> + option(cr<"+-">) + digits<d>> {};

  static constexpr auto dq_body =
      lit<"\"\""> | EntityRef | CharRefBody | (!cr<R"("&)"> + XmlChar);
  static constexpr auto sq_body =
      lit<"''"> | EntityRef | CharRefBody | (!cr<"'&"> + XmlChar);
  struct STRING
      : terminal<as<unquote_str>((lit<"\""> + many(dq_body) + lit<"\"">) |
                                 (lit<"'"> + many(sq_body) + lit<"'">))> {};

  struct StringTemplate
      : terminal<lit<"`"> +
                 many(lit<"{{"> | lit<"}}"> | (!lit<"`"> + XmlChar)) +
                 lit<"`">> {};
  struct StringConstructor
      : terminal<lit<"``["> + many(!lit<"]``"> + XmlChar) + lit<"]``">> {};

  struct Pragma
      : terminal<
            lit<"(#"> + many(XmlSpace) + NameStartChar + many(NameContChar) +
            option(lit<":"> + NameStartChar + many(NameContChar)) +
            option(some(XmlSpace) + many(!lit<"#)"> + XmlChar)) + lit<"#)">> {};

  // ---- names -----------------------------------------------------------

  // A bare reserved word can name a node but cannot be a function call.
  // A qualified name such as fn:true is a single, longer QName token.
  struct NonReservedEqName
      : rule<
            ref<QName> | ref<URIQualifiedName> |
            kw<"after", "allowing", "ancestor", "ancestor-or-self", "and", "as",
               "ascending", "at", "base-uri", "before", "boundary-space", "by",
               "case", "cast", "castable", "catch", "child", "collation",
               "construction", "context", "copy-namespaces", "count",
               "decimal-format", "decimal-separator", "declare", "default",
               "descendant", "descendant-or-self", "descending", "digit", "div",
               "document", "else", "empty", "encoding", "end", "enum", "eq",
               "every", "except", "exponent-separator", "external", "finally",
               "first", "following", "following-or-self", "following-sibling",
               "following-sibling-or-self", "follows", "follows-or-is", "for",
               "ge", "greatest", "group", "grouping-separator", "gt", "idiv",
               "import", "in", "infinity", "inherit", "instance", "intersect",
               "is", "is-not", "key", "last", "lax", "le", "least", "let", "lt",
               "member", "minus-sign", "mod", "module", "NaN", "namespace",
               "ne", "next", "no-inherit", "no-preserve", "of", "only",
               "option", "or", "order", "ordered", "ordering", "otherwise",
               "parent", "pattern-separator", "percent", "per-mille",
               "precedes", "precedes-or-is", "preceding", "preceding-or-self",
               "preceding-sibling", "preceding-sibling-or-self", "preserve",
               "previous", "return", "satisfies", "schema", "self", "sliding",
               "some", "stable", "start", "strict", "strip", "then", "to",
               "trace", "treat", "try", "tumbling", "type", "union",
               "unordered", "validate", "value", "variable", "version", "when",
               "where", "while", "window", "xquery", "zero-digit">> {};

  struct EqName
      : rule<ref<NonReservedEqName> |
             kw<"array", "attribute", "comment", "document-node", "element",
                "empty-sequence", "fn", "function", "gnode", "if", "item",
                "jnode", "map", "namespace-node", "node",
                "processing-instruction", "record", "schema-attribute",
                "schema-element", "switch", "text", "typeswitch">> {};

  struct VarName : rule<lit<"$"> + ref<EqName>> {};

  // Forward declarations: the grammar is mutually recursive top to bottom
  // (expressions reach the primary/postfix layer, which reaches every
  // constructor, which reaches expressions again).
  struct SequenceType;
  struct ItemType;
  struct Expr;
  struct ExprSingle;
  struct NumericLiteral;
  struct ParenExpr;
  struct FunctionItemExpr;
  struct MapConstructor;
  struct ArrayConstructor;
  struct PrimaryExpr;
  struct Prolog;
  struct DirElemConstructor;
  struct VarNameAndType;

  static constexpr auto Occurrence = lit<"?"> | lit<"*"> | lit<"+">;

  static constexpr auto RecordField =
      assign<&ast::FieldDecl::name>(ref<NCName> | ref<STRING>) +
      option(kw<"as"> + assign<&ast::FieldDecl::type>(ref<SequenceType>));
  struct FieldDecl : rule<RecordField> {};
  struct ExtendedFieldDecl
      : rule<option(flag<&ast::FieldDecl::isStatic>(kw<"%static">)) +
             RecordField +
             option(lit<":="> +
                    assign<&ast::FieldDecl::def>(ref<ExprSingle>))> {};

  static constexpr auto NameTestWord =
      ref<EqName> | ref<WildcardName> | lit<"*">;
  static constexpr auto NodeTypeNameUnion =
      some(append<&ast::ItemType::names>(NameTestWord), lit<"|">);

  struct ElementNodeType
      : rule<assign<&ast::ItemType::name>(kw<"element">) + lit<"("> +
             option(NodeTypeNameUnion +
                    option(lit<","> +
                           assign<&ast::ItemType::typeName>(ref<EqName>) +
                           option(flag<&ast::ItemType::nillable>(lit<"?">)))) +
             lit<")">> {};
  struct AttributeNodeType
      : rule<assign<&ast::ItemType::name>(kw<"attribute">) + lit<"("> +
             option(NodeTypeNameUnion +
                    option(lit<","> +
                           assign<&ast::ItemType::typeName>(ref<EqName>))) +
             lit<")">> {};
  struct SchemaElementNodeType
      : rule<assign<&ast::ItemType::name>(kw<"schema-element">) + lit<"("> +
             append<&ast::ItemType::names>(ref<EqName>) + lit<")">> {};
  struct DocumentNodeType
      : rule<assign<&ast::ItemType::name>(kw<"document-node">) + lit<"("> +
             option(append<&ast::ItemType::itemParams>(
                        ref<ElementNodeType> | ref<SchemaElementNodeType>) |
                    NodeTypeNameUnion) +
             lit<")">> {};
  struct XNodeType
      : rule<ref<DocumentNodeType> | ref<ElementNodeType> |
             ref<AttributeNodeType> | ref<SchemaElementNodeType> |
             (assign<&ast::ItemType::name>(kw<"schema-attribute">) + lit<"("> +
              append<&ast::ItemType::names>(ref<EqName>) + lit<")">) |
             (assign<&ast::ItemType::name>(kw<"processing-instruction">) +
              lit<"("> +
              option(append<&ast::ItemType::names>(ref<NCName> | ref<STRING>)) +
              lit<")">) |
             (assign<&ast::ItemType::name>(kw<"comment">) + lit<"("> +
              lit<")">) |
             (assign<&ast::ItemType::name>(kw<"text">) + lit<"("> + lit<")">) |
             (assign<&ast::ItemType::name>(kw<"namespace-node">) + lit<"("> +
              lit<")">) |
             (assign<&ast::ItemType::name>(kw<"node">) + lit<"("> + lit<")">)> {
  };

  struct GNodeType
      : rule<assign<&ast::ItemType::name>(kw<"gnode">) + lit<"("> + lit<")">> {
  };

  static constexpr auto JRootSelector = lit<"("> + lit<")">;
  // A jnode selector's string/number/name constant is kept as raw spelling
  // (never decoded): jnode/gnode are the grammar's least-used corner.
  struct RawNumber
      : terminal<option(lit<"-">) + some(d) + option(lit<"."> + many(d)) +
                 option(cr<"eE"> + option(cr<"+-">) + some(d))> {};
  struct JNodeType
      : rule<assign<&ast::ItemType::name>(kw<"jnode">) + lit<"("> +
             option(
                 (flag<&ast::ItemType::wildcard>(lit<"*">) |
                  flag<&ast::ItemType::rootSelector>(JRootSelector) |
                  append<&ast::ItemType::names>(ref<NCName>) |
                  append<&ast::ItemType::names>(ref<STRING> | ref<RawNumber>)) +
                 option(lit<","> +
                        append<&ast::ItemType::params>(ref<SequenceType>))) +
             lit<")">> {};

  struct TypeTest : rule<ref<GNodeType> | ref<XNodeType> | ref<JNodeType>> {};

  struct Selector : rule<NameTestWord> {};

  // A union member: fed both standalone (SimpleNodeTest) and repeated
  // inside a `(...)` union (NodeTestRule) -- one fragment, not two rules, so
  // both write into the SAME NodeTest node rather than nesting one.
  static constexpr auto SimpleNodeTestMember =
      append<&ast::NodeTest::types>(ref<TypeTest>)  //
      | append<&ast::NodeTest::names>(ref<Selector>);

  struct SimpleNodeTest : rule<SimpleNodeTestMember> {};

  struct NodeTestRule
      : rule<(lit<"("> + SimpleNodeTestMember +
              many(lit<"|"> + SimpleNodeTestMember) + lit<")">)  //
             | ref<SimpleNodeTest>                               //
             | (lit<"{"> + option(assign<&ast::NodeTest::dynamic>(ref<Expr>)) +
                lit<"}">)> {};

  static constexpr auto ChoiceItemType =
      lit<"("> +
      some(append<&ast::ItemType::itemParams>(ref<ItemType>), lit<"|">) +
      lit<")">;

  struct EnumerationType
      : rule<assign<&ast::ItemType::name>(kw<"enum">) + lit<"("> +
             some(append<&ast::ItemType::names>(ref<STRING>), lit<",">) +
             lit<")">> {};

  struct Literal;
  struct Constant
      : rule<ref<Literal> |
             (assign<&ast::UnaryExpr::signs>(lit<"-">) +
              assign<&ast::UnaryExpr::operand>(ref<NumericLiteral>)) |
             ((flag<&ast::BooleanLiteral::value>(kw<"true">) |
               kw<"false">)+lit<"("> +
              lit<")">)> {};
  struct Annotation
      : rule<lit<"%"> + assign<&ast::Annotation::name>(ref<EqName>) +
             option(
                 lit<"("> +
                 some(append<&ast::Annotation::args>(ref<Constant>), lit<",">) +
                 lit<")">)> {};

  static constexpr auto Annotations =
      many(append<&ast::ItemType::annotations>(ref<Annotation>));
  static constexpr auto FunctionKw = kw<"function", "fn">;

  struct TypedFunctionParam
      : rule<option(lit<"$"> + assign<&ast::Param::name>(ref<EqName>) +
                    kw<"as">) +
             assign<&ast::Param::type>(ref<SequenceType>)> {};

  struct FunctionType
      : rule<Annotations +
             (create<ast::ItemType>(
                  assign<&ast::ItemType::name>(FunctionKw) + lit<"("> +
                  flag<&ast::ItemType::wildcard>(lit<"*">) + lit<")">)  //
              | create<ast::ItemType>(
                    assign<&ast::ItemType::name>(FunctionKw) + lit<"("> +
                    many(append<&ast::ItemType::functionParams>(
                             ref<TypedFunctionParam>),
                         lit<",">) +
                    lit<")"> + kw<"as"> +
                    assign<&ast::ItemType::returnType>(ref<SequenceType>)))> {};

  struct TypedArrayType
      : rule<assign<&ast::ItemType::name>(kw<"array">) + lit<"("> +
             append<&ast::ItemType::params>(ref<SequenceType>) + lit<")">> {};
  struct ArrayType : rule<(assign<&ast::ItemType::name>(kw<"array">) +
                           lit<"("> + lit<"*"> + lit<")">)  //
                          | ref<TypedArrayType>> {};

  struct TypedMapType
      : rule<assign<&ast::ItemType::name>(kw<"map">) + lit<"("> +
             append<&ast::ItemType::itemParams>(ref<ItemType>) + lit<","> +
             append<&ast::ItemType::params>(ref<SequenceType>) + lit<")">> {};
  struct MapType : rule<(assign<&ast::ItemType::name>(kw<"map">) + lit<"("> +
                         lit<"*"> + lit<")">)  //
                        | ref<TypedMapType>> {};

  struct TypedRecordType
      : rule<assign<&ast::ItemType::name>(kw<"record">) + lit<"("> +
             many(append<&ast::ItemType::fields>(ref<FieldDecl>), lit<",">) +
             lit<")">> {};
  struct RecordType
      : rule<(assign<&ast::ItemType::name>(kw<"record">) + lit<"("> +
              flag<&ast::ItemType::wildcard>(lit<"*">) + lit<")">)  //
             | ref<TypedRecordType>> {};

  struct AnyItemType
      : rule<assign<&ast::ItemType::name>(kw<"item">) + lit<"("> + lit<")">> {};

  struct RegularItemType
      : rule<ref<AnyItemType> | ref<TypeTest> | ref<MapType> | ref<ArrayType> |
             ref<RecordType> | ref<EnumerationType>> {};

  struct TypeName : rule<assign<&ast::ItemType::name>(ref<EqName>)> {};

  struct ChoiceItemTypeRule : rule<ChoiceItemType> {};

  struct ItemType : rule<ref<RegularItemType> | ref<FunctionType> |
                         ref<TypeName> | ref<ChoiceItemTypeRule>> {};

  struct SequenceType
      : rule<(flag<&ast::SequenceType::emptySequence>(kw<"empty-sequence">) +
              lit<"("> + lit<")">)  //
             | (assign<&ast::SequenceType::itemType>(ref<ItemType>) +
                option(assign<&ast::SequenceType::occurrence>(Occurrence)))> {};

  // `|`-separated: a case clause could not otherwise tell
  // two union members apart.
  static constexpr auto SequenceTypeUnion =
      some(append<&ast::TypeswitchCase::types>(ref<SequenceType>), lit<"|">);

  struct CastTarget
      : rule<ref<TypeName> | ref<ChoiceItemTypeRule> | ref<EnumerationType> |
             ref<TypedArrayType> | ref<TypedMapType> | ref<TypedRecordType>> {};

  // ---- numeric / literal expressions -------------------------------------

  struct NumericLiteral
      : rule<assign<&ast::IntLiteral::value>(ref<IntegerLiteral>)          //
             | assign<&ast::IntLiteral::value>(ref<HexIntegerLiteral>)     //
             | assign<&ast::IntLiteral::value>(ref<BinaryIntegerLiteral>)  //
             | assign<&ast::DecimalLiteral::value>(ref<DecimalLiteral>)    //
             | flag<&ast::DecimalLiteral::isDouble>(
                   assign<&ast::DecimalLiteral::value>(ref<DoubleLiteral>))> {};

  struct QNameLiteral
      : rule<lit<"#"> + assign<&ast::QNameLiteral::name>(ref<EqName>)> {};

  struct Literal : rule<ref<NumericLiteral>                                //
                        | assign<&ast::StringLiteral::value>(ref<STRING>)  //
                        | ref<QNameLiteral>> {};

  // ---- operators ----------------------------------------------------------

  static constexpr auto GeneralComp =
      as<ast::BinOp::eq>(lit<"=">) | as<ast::BinOp::ne>(lit<"!=">) |
      as<ast::BinOp::le>(lit<"<=">) | as<ast::BinOp::lt>(lit<"<">) |
      as<ast::BinOp::ge>(lit<">=">) | as<ast::BinOp::gt>(lit<">">);
  static constexpr auto ValueComp =
      as<ast::BinOp::value_eq>(kw<"eq">) | as<ast::BinOp::value_ne>(kw<"ne">) |
      as<ast::BinOp::value_lt>(kw<"lt">) | as<ast::BinOp::value_le>(kw<"le">) |
      as<ast::BinOp::value_gt>(kw<"gt">) | as<ast::BinOp::value_ge>(kw<"ge">);
  static constexpr auto NodeComp =
      as<ast::BinOp::node_is>(kw<"is">) |
      as<ast::BinOp::node_is_not>(kw<"is-not">) |
      as<ast::BinOp::node_precedes>(lit<"<<">) |
      as<ast::BinOp::node_precedes>(kw<"precedes">) |
      as<ast::BinOp::node_follows>(lit<">>">) |
      as<ast::BinOp::node_follows>(kw<"follows">) |
      as<ast::BinOp::node_precedes_or_is>(kw<"precedes-or-is">) |
      as<ast::BinOp::node_follows_or_is>(kw<"follows-or-is">);

  // ---- axis --------------------------------------------------------------

  static constexpr auto AxisWord =
      kw<"ancestor-or-self", "ancestor", "attribute", "child",
         "descendant-or-self", "descendant", "following-or-self",
         "following-sibling-or-self", "following-sibling", "following",
         "parent", "preceding-or-self", "preceding-sibling-or-self",
         "preceding-sibling", "preceding", "self">;
  struct AxisWordRule : rule<AxisWord> {};

  static constexpr auto Predicate = lit<"["> + ref<Expr> + lit<"]">;

  struct AxisStep
      : rule<(flag<&ast::AxisStep::isParentShortcut>(lit<"..">)  //
              | (flag<&ast::AxisStep::isAttributeShortcut>(lit<"@">) +
                 assign<&ast::AxisStep::test>(ref<NodeTestRule>))  //
              | (assign<&ast::AxisStep::axis>(ref<AxisWordRule>) + lit<"::"> +
                 assign<&ast::AxisStep::test>(ref<NodeTestRule>))  //
              | assign<&ast::AxisStep::test>(ref<SimpleNodeTest>)) +
             many(lit<"["> + append<&ast::AxisStep::predicates>(ref<Expr>) +
                  lit<"]">)> {};

  // ---- arguments / calls / postfix ---------------------------------------

  struct Argument
      : rule<create<ast::ArgPlaceholder>(lit<"?">) | ref<ExprSingle>> {};

  struct KeywordArgument
      : rule<assign<&ast::KeywordArg::name>(ref<EqName>) + lit<":="> +
             assign<&ast::KeywordArg::value>(ref<Argument>)> {};

  struct PositionalArgumentList
      : rule<lit<"("> +
             many(append<&ast::Arguments::positional>(ref<Argument>),
                  lit<",">) +
             lit<")">> {};

  struct ArgumentList
      : rule<lit<"("> +
             option(
                 (some(append<&ast::Arguments::positional>(ref<Argument>),
                       lit<",">) +
                  option(lit<","> + some(append<&ast::Arguments::keyword>(
                                             ref<KeywordArgument>),
                                         lit<",">)))  //
                 | (some(append<&ast::Arguments::keyword>(ref<KeywordArgument>),
                         lit<",">))) +
             lit<")">> {};

  struct FunctionCall
      : rule<assign<&ast::CallExpr::name>(ref<NonReservedEqName>) +
             assign<&ast::CallExpr::args>(ref<ArgumentList>)> {};

  struct MarkedNCName : rule<as<strip_hash>(lit<"#"> + ref<QName>)> {};

  struct VarRef : rule<lit<"$"> + assign<&ast::VarRef::name>(ref<EqName>)> {};

  struct KeySpecifier
      : rule<assign<&ast::Lookup::key>(ref<QName>)                          //
             | assign<&ast::Lookup::key>(ref<STRING> | ref<RawNumber>)      //
             | assign<&ast::Lookup::key>(lit<".">)                          //
             | assign<&ast::Lookup::keyExpr>(ref<VarRef> | ref<ParenExpr>)  //
             | flag<&ast::Lookup::wildcard>(lit<"*">)> {};

  struct Lookup : rule<lit<"?"> + ref<KeySpecifier>> {};

  struct RestrictedDynamicCall
      : rule<assign<&ast::PostfixExpr::base>(
                 ref<VarRef> | ref<ParenExpr> | ref<FunctionItemExpr> |
                 ref<MapConstructor> | ref<ArrayConstructor>) +
             append<&ast::PostfixExpr::suffixes>(ref<PositionalArgumentList>)> {
  };

  static constexpr auto PostfixSuffixAlt =
      (lit<"["> + append<&ast::PostfixExpr::suffixes>(ref<Expr>) + lit<"]">)  //
      | append<&ast::PostfixExpr::suffixes>(ref<PositionalArgumentList>)      //
      | append<&ast::PostfixExpr::suffixes>(ref<Lookup>)                      //
      | append<&ast::PostfixExpr::suffixes>(create<ast::MethodCall>(
            lit<"=?>"> + assign<&ast::MethodCall::name>(ref<QName>) +
            assign<&ast::MethodCall::args>(ref<PositionalArgumentList>)));

  // No suffix: adopt PrimaryExpr's own node as-is, so a bare literal
  // surfaces as itself and not wrapped in an empty PostfixExpr.
  struct PostfixExprRule
      : rule<(assign<&ast::PostfixExpr::base>(ref<PrimaryExpr>) +
              some(PostfixSuffixAlt))  //
             | ref<PrimaryExpr>> {};

  // ---- constructors -------------------------------------------------------

  struct QNameLiteralText : rule<as<strip_hash>(lit<"#"> + ref<EqName>)> {};

  struct CompName
      : rule<assign<&ast::CompName::literal>(ref<QNameLiteralText>)  //
             | assign<&ast::CompName::literal>(ref<EqName>)          //
             | (lit<"{"> + assign<&ast::CompName::dynamic>(ref<Expr>) +
                lit<"}">)> {};

  struct CompNCName
      : rule<assign<&ast::CompName::literal>(ref<MarkedNCName>)  //
             | assign<&ast::CompName::literal>(ref<NCName>)      //
             | (lit<"{"> + assign<&ast::CompName::dynamic>(ref<Expr>) +
                lit<"}">)> {};

  static constexpr auto EnclosedExpr =
      lit<"{"> + option(assign<&ast::ComputedConstructor::content>(ref<Expr>)) +
      lit<"}">;

  struct ComputedConstructor
      : rule<(assign<&ast::ComputedConstructor::kind>(
                  as<ast::ConstructorKind::document>(kw<"document">)) +
              EnclosedExpr)  //
             | (assign<&ast::ComputedConstructor::kind>(
                    as<ast::ConstructorKind::element>(kw<"element">)) +
                assign<&ast::ComputedConstructor::name>(ref<CompName>) +
                EnclosedExpr)  //
             | (assign<&ast::ComputedConstructor::kind>(
                    as<ast::ConstructorKind::attribute>(kw<"attribute">)) +
                assign<&ast::ComputedConstructor::name>(ref<CompName>) +
                EnclosedExpr)  //
             | (assign<&ast::ComputedConstructor::kind>(
                    as<ast::ConstructorKind::namespace_>(kw<"namespace">)) +
                assign<&ast::ComputedConstructor::name>(ref<CompNCName>) +
                EnclosedExpr)  //
             | (assign<&ast::ComputedConstructor::kind>(
                    as<ast::ConstructorKind::text>(kw<"text">)) +
                EnclosedExpr)  //
             | (assign<&ast::ComputedConstructor::kind>(
                    as<ast::ConstructorKind::comment>(kw<"comment">)) +
                EnclosedExpr)  //
             |
             (assign<&ast::ComputedConstructor::kind>(
                  as<ast::ConstructorKind::pi>(kw<"processing-instruction">)) +
              assign<&ast::ComputedConstructor::name>(ref<CompNCName>) +
              EnclosedExpr)> {};

  // ---- direct constructors --------------------------------------------
  // The element form of a direct constructor:
  // per-state lexing needs no lexer-mode mechanism for it.

  struct TagOpen : terminal<as<strip_hash>(
                       lit<"<"> + NameStartChar + many(NameContChar) +
                       option(lit<":"> + NameStartChar + many(NameContChar)))> {
  };
  struct AttrTextQuot
      : terminal<some(lit<"\"\""> | lit<"{{"> | lit<"}}"> | EntityRef |
                      CharRefBody | (!cr<R"("{}&<)"> + XmlChar))> {};
  struct AttrTextApos
      : terminal<some(lit<"''"> | lit<"{{"> | lit<"}}"> | EntityRef |
                      CharRefBody | (!cr<"'{}&<"> + XmlChar))> {};
  struct ElemText : terminal<some(lit<"{{"> | lit<"}}"> | EntityRef |
                                  CharRefBody | (!cr<"&<{}"> + XmlChar))> {};
  struct CDataSection
      : terminal<lit<"<![CDATA["> + many(!lit<"]]>"> + XmlChar) + lit<"]]>">> {
  };
  struct DirCommentTerm
      : terminal<lit<"<!--"> + many(!lit<"--"> + XmlChar) + lit<"-->">> {};
  struct DirPITerm
      : terminal<lit<"<?"> + !ikw<"xml"> + NameStartChar + many(NameContChar) +
                 option(some(XmlSpace) + many(!lit<"?>"> + XmlChar)) +
                 lit<"?>">> {};

  // XML text has no trivia. Tag syntax allows XML whitespace; a braced
  // expression restores the query's own trivia only between its braces.
  static constexpr auto AttrStart =
      assign<&ast::DirAttr::name>(ref<QName>) + lit<"=">;
  static constexpr auto AttrExpr = skip(
      ignore<WS>, hide<COMMENT>,
      lit<"{"> + option(append<&ast::DirAttr::value>(ref<Expr>)) + lit<"}">);
  struct DirAttr
      : rule<tight(
            (skip(ignore<WS>, hide<>, AttrStart + lit<"\"">) +
             many(append<&ast::DirAttr::value>(ref<AttrTextQuot>) | AttrExpr) +
             lit<"\"">) |
            (skip(ignore<WS>, hide<>, AttrStart + lit<"'">) +
             many(append<&ast::DirAttr::value>(ref<AttrTextApos>) | AttrExpr) +
             lit<"'">))> {};

  struct TagClose : terminal<as<[](std::string_view text) {
    return text.size() < 2 ? std::string_view{} : text.substr(2);
  }>(lit<"</"> + NameStartChar + many(NameContChar) +
                    option(lit<":"> + NameStartChar + many(NameContChar)))> {};
  static constexpr auto DirContentItem =
      append<&ast::DirElemConstructor::content>(ref<ElemText>) |
      append<&ast::DirElemConstructor::content>(ref<CDataSection>) |
      append<&ast::DirElemConstructor::content>(ref<DirCommentTerm>) |
      append<&ast::DirElemConstructor::content>(ref<DirPITerm>) |
      append<&ast::DirElemConstructor::content>(ref<DirElemConstructor>) |
      skip(ignore<WS>, hide<COMMENT>,
           lit<"{"> +
               option(append<&ast::DirElemConstructor::content>(ref<Expr>)) +
               lit<"}">);
  struct DirElemConstructor
      : rule<skip(ignore<WS>, hide<>,
                  assign<&ast::DirElemConstructor::name>(ref<TagOpen>) +
                      many(gap::has(XmlSpace) +
                           append<&ast::DirElemConstructor::attributes>(
                               ref<DirAttr>)) +
                      (flag<&ast::DirElemConstructor::selfClosing>(lit<"/>">) |
                       tight(lit<">"> + many(DirContentItem) +
                             skip(ignore<WS>, hide<>,
                                  assign<&ast::DirElemConstructor::closeName>(
                                      ref<TagClose>) +
                                      lit<">">))))> {};

  struct DirCommentConstructor
      : rule<assign<&ast::DirComment::text>(ref<DirCommentTerm>)> {};
  struct DirPIConstructor : rule<assign<&ast::DirPI::text>(ref<DirPITerm>)> {};

  struct NodeConstructor
      : rule<ref<DirElemConstructor> | ref<DirCommentConstructor> |
             ref<DirPIConstructor> | ref<ComputedConstructor>> {};

  // ---- map / array / mode / function-item constructors --------------------

  struct MapEntry : rule<assign<&ast::MapEntry::key>(ref<ExprSingle>) +
                         option(lit<":"> + assign<&ast::MapEntry::value>(
                                               ref<ExprSingle>))> {};

  struct MapConstructor
      : rule<option(kw<"map">) + lit<"{"> +
             many(append<&ast::MapConstructor::entries>(ref<MapEntry>),
                  lit<",">) +
             lit<"}">> {};

  struct ArrayConstructor
      : rule<(lit<"["> +
              many(append<&ast::ArrayConstructor::items>(ref<ExprSingle>),
                   lit<",">) +
              lit<"]">)  //
             | (flag<&ast::ArrayConstructor::curly>(kw<"array">) + lit<"{"> +
                option(assign<&ast::ArrayConstructor::body>(ref<Expr>)) +
                lit<"}">)> {};

  struct OrderedExpr
      : rule<flag<&ast::ModeExpr::ordered>(kw<"ordered">) + lit<"{"> +
             option(assign<&ast::ModeExpr::body>(ref<Expr>)) + lit<"}">> {};
  struct UnorderedExpr
      : rule<kw<"unordered"> + lit<"{"> +
             option(assign<&ast::ModeExpr::body>(ref<Expr>)) + lit<"}">> {};

  struct ContextItemExpr : rule<create<ast::ContextItemExpr>(lit<".">)> {};

  struct ParenExpr
      : rule<lit<"("> + option(assign<&ast::ParenExpr::body>(ref<Expr>)) +
             lit<")">> {};

  struct NamedFunctionRef
      : rule<assign<&ast::NamedFunctionRef::name>(ref<EqName>) + lit<"#"> +
             assign<&ast::NamedFunctionRef::arity>(ref<IntegerLiteral>)> {};

  // A fragment, not a rule<>: it writes into the enclosing InlineFunctionExpr
  // directly, and a rule<> of its own would give that node a second head.
  static constexpr auto FunctionSignature =
      lit<"("> +
      many(append<&ast::InlineFunctionExpr::params>(ref<VarNameAndType>),
           lit<",">) +
      lit<")"> +
      option(kw<"as"> +
             assign<&ast::InlineFunctionExpr::returnType>(ref<SequenceType>));

  struct InlineFunctionExprRule
      : rule<many(append<&ast::InlineFunctionExpr::annotations>(
                 ref<Annotation>)) +
             FunctionKw + option(FunctionSignature) + lit<"{"> +
             option(assign<&ast::InlineFunctionExpr::body>(ref<Expr>)) +
             lit<"}">> {};

  struct FunctionItemExpr
      : rule<ref<NamedFunctionRef> | ref<InlineFunctionExprRule>> {};

  struct StringTemplateExpr
      : rule<assign<&ast::StringTemplateExpr::raw>(ref<StringTemplate>)> {};
  struct StringConstructorExpr
      : rule<assign<&ast::StringConstructorExpr::raw>(ref<StringConstructor>)> {
  };

  struct UnaryLookup : rule<ref<Lookup>> {};

  struct PrimaryExpr : rule<ref<ArrayConstructor>         //
                            | ref<Literal>                //
                            | ref<ContextItemExpr>        //
                            | ref<FunctionCall>           //
                            | ref<FunctionItemExpr>       //
                            | ref<MapConstructor>         //
                            | ref<NodeConstructor>        //
                            | ref<OrderedExpr>            //
                            | ref<ParenExpr>              //
                            | ref<StringTemplateExpr>     //
                            | ref<StringConstructorExpr>  //
                            | ref<UnaryLookup>            //
                            | ref<UnorderedExpr>          //
                            | ref<VarRef>> {};

  // ---- precedence ladder ---------------------------------------------------

  struct ValidateExpr
      : rule<kw<"validate"> +
             option(assign<&ast::ValidateExpr::mode>(kw<"lax", "strict">) |
                    (kw<"type"> +
                     assign<&ast::ValidateExpr::typeName>(ref<EqName>))) +
             lit<"{"> + assign<&ast::ValidateExpr::body>(ref<Expr>) +
             lit<"}">> {};

  struct ExtensionExpr
      : rule<some(append<&ast::ExtensionExpr::pragmas>(ref<Pragma>)) +
             lit<"{"> + option(assign<&ast::ExtensionExpr::body>(ref<Expr>)) +
             lit<"}">> {};

  struct StepExpr : rule<ref<PostfixExprRule> | ref<AxisStep>> {};

  struct RelativePathExpr
      : infix<StepExpr, ast::BinaryExpr,
              left(as<ast::BinOp::path_descendant>(lit<"//">) |
                   as<ast::BinOp::path_child>(lit<"/">))> {};

  struct AbsolutePathExpr
      : rule<(flag<&ast::AbsolutePathExpr::doubleSlash>(lit<"//">) +
              assign<&ast::AbsolutePathExpr::rest>(ref<RelativePathExpr>))  //
             | (lit<"/"> + option(assign<&ast::AbsolutePathExpr::rest>(
                               ref<RelativePathExpr>)))> {};

  struct PathExpr : rule<ref<AbsolutePathExpr> | ref<RelativePathExpr>> {};

  struct SimpleMapExpr : infix<PathExpr, ast::BinaryExpr,
                               left(as<ast::BinOp::simple_map>(lit<"!">))> {};

  struct ValueExpr
      : rule<ref<ValidateExpr> | ref<ExtensionExpr> | ref<SimpleMapExpr>> {};

  struct SignRun : rule<some(lit<"+"> | lit<"-">)> {};

  struct UnaryExpr : rule<(assign<&ast::UnaryExpr::signs>(ref<SignRun>) +
                           assign<&ast::UnaryExpr::operand>(ref<ValueExpr>))  //
                          | ref<ValueExpr>> {};

  struct ArrowTarget : rule<ref<FunctionCall> | ref<RestrictedDynamicCall>> {};

  struct ArrowStep
      : rule<(lit<"=>"> + assign<&ast::ArrowStep::target>(ref<ArrowTarget>))  //
             | (flag<&ast::ArrowStep::mapping>(lit<"=!>">) +
                assign<&ast::ArrowStep::target>(ref<ArrowTarget>))> {};

  // No arrow step: adopt UnaryExpr's own node, not an empty ArrowExpr.
  struct ArrowExprRule
      : rule<(assign<&ast::ArrowExpr::base>(ref<UnaryExpr>) +
              some(append<&ast::ArrowExpr::steps>(ref<ArrowStep>)))  //
             | ref<UnaryExpr>> {};

  struct PipelineExpr : infix<ArrowExprRule, ast::BinaryExpr,
                              left(as<ast::BinOp::pipeline>(lit<"->">))> {};

  struct CastExpr
      : rule<(assign<&ast::CastExpr::operand>(ref<PipelineExpr>) + kw<"cast"> +
              kw<"as"> + assign<&ast::CastExpr::target>(ref<CastTarget>) +
              option(assign<&ast::CastExpr::occurrence>(Occurrence)))  //
             | ref<PipelineExpr>> {};

  struct CastableExpr
      : rule<(assign<&ast::CastableExpr::operand>(ref<CastExpr>) +
              kw<"castable"> + kw<"as"> +
              assign<&ast::CastableExpr::target>(ref<CastTarget>) +
              option(assign<&ast::CastableExpr::occurrence>(Occurrence)))  //
             | ref<CastExpr>> {};

  struct TreatExpr : rule<(assign<&ast::TreatExpr::operand>(ref<CastableExpr>) +
                           kw<"treat"> + kw<"as"> +
                           assign<&ast::TreatExpr::type>(ref<SequenceType>))  //
                          | ref<CastableExpr>> {};

  struct InstanceOfExpr
      : rule<(assign<&ast::InstanceOfExpr::operand>(ref<TreatExpr>) +
              kw<"instance"> + kw<"of"> +
              assign<&ast::InstanceOfExpr::type>(ref<SequenceType>))  //
             | ref<TreatExpr>> {};

  // Binary operators from `+:=` (tightest) to `or` (loosest).
  struct OrExpr
      : infix<InstanceOfExpr, ast::BinaryExpr,
              levels(left(as<ast::BinOp::record_put>(lit<"+:=">)),
                     left(as<ast::BinOp::intersect>(kw<"intersect">) |
                          as<ast::BinOp::except>(kw<"except">)),
                     left(as<ast::BinOp::union_>(kw<"union">) |
                          as<ast::BinOp::union_>(lit<"|">)),
                     left(as<ast::BinOp::mul>(lit<"*">) |
                          as<ast::BinOp::mul>(lit<"×">) |
                          as<ast::BinOp::div_>(kw<"div">) |
                          as<ast::BinOp::div_>(lit<"÷">) |
                          as<ast::BinOp::idiv>(kw<"idiv">) |
                          as<ast::BinOp::mod>(kw<"mod">)),
                     left(as<ast::BinOp::add>(lit<"+">) |
                          as<ast::BinOp::sub>(lit<"-">)),
                     nonassoc(as<ast::BinOp::range>(kw<"to">)),
                     left(as<ast::BinOp::concat>(lit<"||">)),
                     left(as<ast::BinOp::otherwise_>(kw<"otherwise">)),
                     nonassoc(ValueComp | GeneralComp | NodeComp),
                     left(as<ast::BinOp::and_>(kw<"and">)),
                     left(as<ast::BinOp::or_>(kw<"or">)))> {};

  // ---- FLWOR ---------------------------------------------------------------

  struct VarNameAndType
      : rule<lit<"$"> + assign<&ast::Param::name>(ref<EqName>) +
             option(kw<"as"> + assign<&ast::Param::type>(ref<SequenceType>))> {
  };

  struct ForItemBinding
      : rule<assign<&ast::ForBinding::name>(ref<VarName>) +
             option(kw<"as"> +
                    assign<&ast::ForBinding::type>(ref<SequenceType>)) +
             option(flag<&ast::ForBinding::allowingEmpty>(kw<"allowing">) +
                    kw<"empty">) +
             option(kw<"at"> + assign<&ast::ForBinding::posVar>(ref<VarName>)) +
             kw<"in"> + assign<&ast::ForBinding::source>(ref<ExprSingle>)> {};

  struct ForMemberBinding
      : rule<flag<&ast::ForBinding::isMember>(kw<"member">) +
             assign<&ast::ForBinding::name>(ref<VarName>) +
             option(kw<"as"> +
                    assign<&ast::ForBinding::type>(ref<SequenceType>)) +
             option(kw<"at"> + assign<&ast::ForBinding::posVar>(ref<VarName>)) +
             kw<"in"> + assign<&ast::ForBinding::source>(ref<ExprSingle>)> {};

  struct ForEntryBinding
      : rule<
            (flag<&ast::ForBinding::isEntry>(kw<"key">) +
             assign<&ast::ForBinding::keyName>(ref<VarName>) +
             option(kw<"as"> +
                    assign<&ast::ForBinding::keyType>(ref<SequenceType>)) +
             option(kw<"value"> + assign<&ast::ForBinding::name>(ref<VarName>) +
                    option(kw<"as"> +
                           assign<&ast::ForBinding::type>(ref<SequenceType>))) +
             option(kw<"at"> + assign<&ast::ForBinding::posVar>(ref<VarName>)) +
             kw<"in"> + assign<&ast::ForBinding::source>(ref<ExprSingle>))  //
            |
            (flag<&ast::ForBinding::isEntry>(kw<"value">) +
             assign<&ast::ForBinding::name>(ref<VarName>) +
             option(kw<"as"> +
                    assign<&ast::ForBinding::type>(ref<SequenceType>)) +
             option(kw<"at"> + assign<&ast::ForBinding::posVar>(ref<VarName>)) +
             kw<"in"> + assign<&ast::ForBinding::source>(ref<ExprSingle>))> {};

  struct ForBinding : rule<ref<ForItemBinding> | ref<ForMemberBinding> |
                           ref<ForEntryBinding>> {};

  struct ForClause
      : rule<kw<"for"> +
             some(append<&ast::ForClause::bindings>(ref<ForBinding>),
                  lit<",">)> {};

  struct LetValueBinding
      : rule<assign<&ast::LetBinding::name>(ref<VarName>) +
             option(kw<"as"> +
                    assign<&ast::LetBinding::type>(ref<SequenceType>)) +
             lit<":="> + assign<&ast::LetBinding::value>(ref<ExprSingle>)> {};

  struct LetSequenceBinding
      : rule<lit<"$"> + assign<&ast::LetBinding::destructuring>(lit<"(">) +
             some(append<&ast::LetBinding::names>(ref<VarNameAndType>),
                  lit<",">) +
             lit<")"> +
             option(kw<"as"> +
                    assign<&ast::LetBinding::type>(ref<SequenceType>)) +
             lit<":="> + assign<&ast::LetBinding::value>(ref<ExprSingle>)> {};

  struct LetArrayBinding
      : rule<lit<"$"> + assign<&ast::LetBinding::destructuring>(lit<"[">) +
             some(append<&ast::LetBinding::names>(ref<VarNameAndType>),
                  lit<",">) +
             lit<"]"> +
             option(kw<"as"> +
                    assign<&ast::LetBinding::type>(ref<SequenceType>)) +
             lit<":="> + assign<&ast::LetBinding::value>(ref<ExprSingle>)> {};

  struct LetMapBinding
      : rule<lit<"$"> + assign<&ast::LetBinding::destructuring>(lit<"{">) +
             some(append<&ast::LetBinding::names>(ref<VarNameAndType>),
                  lit<",">) +
             lit<"}"> +
             option(kw<"as"> +
                    assign<&ast::LetBinding::type>(ref<SequenceType>)) +
             lit<":="> + assign<&ast::LetBinding::value>(ref<ExprSingle>)> {};

  struct LetBinding : rule<ref<LetValueBinding> | ref<LetSequenceBinding> |
                           ref<LetArrayBinding> | ref<LetMapBinding>> {};

  struct LetClause
      : rule<kw<"let"> +
             some(append<&ast::LetClause::bindings>(ref<LetBinding>),
                  lit<",">)> {};

  struct WindowVarSpec
      : rule<option(assign<&ast::WindowVarSpec::current>(ref<VarName>)) +
             option(kw<"at"> +
                    assign<&ast::WindowVarSpec::posVar>(ref<VarName>)) +
             option(kw<"previous"> +
                    assign<&ast::WindowVarSpec::previous>(ref<VarName>)) +
             option(kw<"next"> +
                    assign<&ast::WindowVarSpec::next>(ref<VarName>))> {};

  struct WindowStartCondition
      : rule<kw<"start"> +
             assign<&ast::WindowCondition::vars>(ref<WindowVarSpec>) +
             option(kw<"when"> +
                    assign<&ast::WindowCondition::when>(ref<ExprSingle>))> {};

  struct WindowEndCondition
      : rule<option(flag<&ast::WindowCondition::only>(kw<"only">)) + kw<"end"> +
             assign<&ast::WindowCondition::vars>(ref<WindowVarSpec>) +
             option(kw<"when"> +
                    assign<&ast::WindowCondition::when>(ref<ExprSingle>))> {};

  struct TumblingWindowClause
      : rule<kw<"tumbling"> + kw<"window"> +
             assign<&ast::WindowClause::name>(ref<VarName>) +
             option(kw<"as"> +
                    assign<&ast::WindowClause::type>(ref<SequenceType>)) +
             kw<"in"> + assign<&ast::WindowClause::source>(ref<ExprSingle>) +
             option(
                 assign<&ast::WindowClause::start>(ref<WindowStartCondition>)) +
             option(assign<&ast::WindowClause::end>(ref<WindowEndCondition>))> {
  };

  struct SlidingWindowClause
      : rule<flag<&ast::WindowClause::sliding>(kw<"sliding">) + kw<"window"> +
             assign<&ast::WindowClause::name>(ref<VarName>) +
             option(kw<"as"> +
                    assign<&ast::WindowClause::type>(ref<SequenceType>)) +
             kw<"in"> + assign<&ast::WindowClause::source>(ref<ExprSingle>) +
             option(
                 assign<&ast::WindowClause::start>(ref<WindowStartCondition>)) +
             assign<&ast::WindowClause::end>(ref<WindowEndCondition>)> {};

  struct WindowClause : rule<kw<"for"> + (ref<TumblingWindowClause> |
                                          ref<SlidingWindowClause>)> {};

  struct WhereClause
      : rule<kw<"where"> + assign<&ast::WhereClause::cond>(ref<ExprSingle>)> {};
  struct WhileClause
      : rule<kw<"while"> + assign<&ast::WhileClause::cond>(ref<ExprSingle>)> {};
  struct TraceClause
      : rule<kw<"trace"> + assign<&ast::TraceClause::value>(ref<ExprSingle>)> {
  };
  struct CountClause
      : rule<kw<"count"> + assign<&ast::CountClause::name>(ref<VarName>)> {};

  struct GroupingSpec
      : rule<assign<&ast::GroupingSpec::name>(ref<VarName>) +
             option(option(kw<"as"> + assign<&ast::GroupingSpec::type>(
                                          ref<SequenceType>)) +
                    lit<":="> +
                    assign<&ast::GroupingSpec::value>(ref<ExprSingle>)) +
             option(kw<"collation"> +
                    assign<&ast::GroupingSpec::collation>(ref<STRING>))> {};

  struct GroupByClause
      : rule<kw<"group"> + kw<"by"> +
             some(append<&ast::GroupByClause::specs>(ref<GroupingSpec>),
                  lit<",">)> {};

  struct OrderSpec
      : rule<assign<&ast::OrderSpec::value>(ref<ExprSingle>) +
             option(assign<&ast::OrderSpec::direction>(
                 kw<"ascending", "descending">)) +
             option(kw<"empty"> +
                    (flag<&ast::OrderSpec::emptyGreatest>(kw<"greatest">)  //
                     | flag<&ast::OrderSpec::emptyLeast>(kw<"least">))) +
             option(kw<"collation"> +
                    assign<&ast::OrderSpec::collation>(ref<STRING>))> {};

  struct OrderByClause
      : rule<option(flag<&ast::OrderByClause::stable>(kw<"stable">)) +
             kw<"order"> + kw<"by"> +
             some(append<&ast::OrderByClause::specs>(ref<OrderSpec>),
                  lit<",">)> {};

  static constexpr auto InitialClause =
      append<&ast::FlworExpr::clauses>(ref<ForClause>)    //
      | append<&ast::FlworExpr::clauses>(ref<LetClause>)  //
      | append<&ast::FlworExpr::clauses>(ref<WindowClause>);
  static constexpr auto IntermediateClause =
      InitialClause                                           //
      | append<&ast::FlworExpr::clauses>(ref<WhereClause>)    //
      | append<&ast::FlworExpr::clauses>(ref<GroupByClause>)  //
      | append<&ast::FlworExpr::clauses>(ref<OrderByClause>)  //
      | append<&ast::FlworExpr::clauses>(ref<CountClause>)    //
      | append<&ast::FlworExpr::clauses>(ref<WhileClause>)    //
      | append<&ast::FlworExpr::clauses>(ref<TraceClause>);

  struct FlworExpr
      : rule<InitialClause + many(IntermediateClause) + kw<"return"> +
             assign<&ast::FlworExpr::result>(ref<ExprSingle>)> {};

  // ---- quantified / switch / typeswitch / if / try-catch -------------------

  struct QuantifierBinding
      : rule<assign<&ast::QuantifierBinding::name>(ref<VarName>) +
             option(kw<"as"> +
                    assign<&ast::QuantifierBinding::type>(ref<SequenceType>)) +
             kw<"in"> +
             assign<&ast::QuantifierBinding::source>(ref<ExprSingle>)> {};

  struct QuantifiedExpr
      : rule<(kw<"some"> | flag<&ast::QuantifiedExpr::every>(kw<"every">)) +
             some(
                 append<&ast::QuantifiedExpr::bindings>(ref<QuantifierBinding>),
                 lit<",">) +
             kw<"satisfies"> +
             assign<&ast::QuantifiedExpr::predicate>(ref<ExprSingle>)> {};

  struct SwitchCaseClause
      : rule<some(kw<"case"> +
                  append<&ast::SwitchCaseClause::operands>(ref<Expr>)) +
             kw<"return"> +
             assign<&ast::SwitchCaseClause::result>(ref<ExprSingle>)> {};

  static constexpr auto SwitchCasesBody =
      some(append<&ast::SwitchExpr::cases>(ref<SwitchCaseClause>)) +
      kw<"default"> + kw<"return"> +
      assign<&ast::SwitchExpr::defaultResult>(ref<ExprSingle>);

  struct SwitchExpr
      : rule<kw<"switch"> + lit<"("> +
             option(assign<&ast::SwitchExpr::comparand>(ref<Expr>)) + lit<")"> +
             (SwitchCasesBody | (lit<"{"> + SwitchCasesBody + lit<"}">))> {};

  struct CaseClause
      : rule<kw<"case"> +
             option(assign<&ast::TypeswitchCase::varName>(ref<VarName>) +
                    kw<"as">) +
             SequenceTypeUnion + kw<"return"> +
             assign<&ast::TypeswitchCase::result>(ref<ExprSingle>)> {};

  static constexpr auto TypeswitchCasesBody =
      some(append<&ast::TypeswitchExpr::cases>(ref<CaseClause>)) +
      kw<"default"> +
      option(assign<&ast::TypeswitchExpr::defaultVarName>(ref<VarName>)) +
      kw<"return"> +
      assign<&ast::TypeswitchExpr::defaultResult>(ref<ExprSingle>);

  struct TypeswitchExpr
      : rule<kw<"typeswitch"> + lit<"("> +
             assign<&ast::TypeswitchExpr::operand>(ref<Expr>) + lit<")"> +
             (TypeswitchCasesBody |
              (lit<"{"> + TypeswitchCasesBody + lit<"}">))> {};

  struct IfExpr
      : rule<kw<"if"> + lit<"("> + assign<&ast::IfExpr::cond>(ref<Expr>) +
             lit<")"> +
             ((kw<"then"> + assign<&ast::IfExpr::thenBranch>(ref<ExprSingle>) +
               kw<"else"> +
               assign<&ast::IfExpr::elseBranch>(ref<ExprSingle>))  //
              |
              (lit<"{"> + option(assign<&ast::IfExpr::thenBranch>(ref<Expr>)) +
               lit<"}"> +
               option(kw<"else"> +
                      (assign<&ast::IfExpr::elseBranch>(ref<IfExpr>) |
                       (lit<"{"> +
                        option(assign<&ast::IfExpr::elseBranch>(ref<Expr>)) +
                        lit<"}">)))))> {};

  struct CatchClause
      : rule<kw<"catch"> +
             some(append<&ast::CatchClause::tests>(NameTestWord), lit<"|">) +
             lit<"{"> + option(assign<&ast::CatchClause::body>(ref<Expr>)) +
             lit<"}">> {};

  struct TryCatchExpr
      : rule<kw<"try"> + lit<"{"> +
             option(assign<&ast::TryCatchExpr::tryBody>(ref<Expr>)) + lit<"}"> +
             ((some(append<&ast::TryCatchExpr::catches>(ref<CatchClause>)) +
               option(
                   kw<"finally"> + lit<"{"> +
                   option(assign<&ast::TryCatchExpr::finallyBody>(ref<Expr>)) +
                   lit<"}">))  //
              | (kw<"finally"> + lit<"{"> +
                 option(assign<&ast::TryCatchExpr::finallyBody>(ref<Expr>)) +
                 lit<"}">))> {};

  // ---- Update Facility 1.0 --------------------------------------------------

  struct InsertExpr
      : rule<kw<"insert"> +
             (kw<"node"> | flag<&ast::InsertExpr::nodes>(kw<"nodes">)) +
             assign<&ast::InsertExpr::source>(ref<ExprSingle>) +
             ((option(kw<"as"> +
                      assign<&ast::InsertExpr::position>(kw<"first", "last">)) +
               assign<&ast::InsertExpr::target>(kw<"into">))   //
              | assign<&ast::InsertExpr::target>(kw<"after">)  //
              | assign<&ast::InsertExpr::target>(kw<"before">)) +
             assign<&ast::InsertExpr::targetExpr>(ref<ExprSingle>)> {};

  struct DeleteExpr
      : rule<kw<"delete"> +
             (kw<"node"> | flag<&ast::DeleteExpr::nodes>(kw<"nodes">)) +
             assign<&ast::DeleteExpr::target>(ref<ExprSingle>)> {};

  struct ReplaceExpr
      : rule<kw<"replace"> +
             option(flag<&ast::ReplaceExpr::valueOf>(kw<"value">) + kw<"of">) +
             kw<"node"> + assign<&ast::ReplaceExpr::target>(ref<ExprSingle>) +
             kw<"with"> + assign<&ast::ReplaceExpr::with>(ref<ExprSingle>)> {};

  struct RenameExpr
      : rule<kw<"rename"> + kw<"node"> +
             assign<&ast::RenameExpr::target>(ref<ExprSingle>) + kw<"as"> +
             assign<&ast::RenameExpr::newName>(ref<ExprSingle>)> {};

  struct CopyBinding
      : rule<lit<"$"> + assign<&ast::CopyBinding::name>(ref<EqName>) +
             lit<":="> + assign<&ast::CopyBinding::value>(ref<ExprSingle>)> {};

  struct TransformExpr
      : rule<kw<"copy"> +
             some(append<&ast::TransformExpr::bindings>(ref<CopyBinding>),
                  lit<",">) +
             kw<"modify"> +
             assign<&ast::TransformExpr::modify>(ref<ExprSingle>) +
             kw<"return"> +
             assign<&ast::TransformExpr::result>(ref<ExprSingle>)> {};

  // ---- exprSingle / expr ----------------------------------------------------

  struct ExprSingle
      : rule<ref<FlworExpr> | ref<QuantifiedExpr> | ref<SwitchExpr> |
             ref<TypeswitchExpr> | ref<IfExpr> | ref<TryCatchExpr> |
             ref<InsertExpr> | ref<DeleteExpr> | ref<RenameExpr> |
             ref<ReplaceExpr> | ref<TransformExpr> | ref<OrExpr>> {};

  struct Expr : rule<some(append<&ast::SequenceExpr::items>(ref<ExprSingle>),
                          lit<",">)> {};

  // ---- prolog / declarations -------------------------------------------

  struct Setter
      : rule<(kw<"declare"> + assign<&ast::Setter::kind>(kw<"boundary-space">) +
              assign<&ast::Setter::value1>(kw<"preserve", "strip">))  //
             | (kw<"declare"> + kw<"default"> +
                assign<&ast::Setter::kind>(kw<"collation">) +
                assign<&ast::Setter::value1>(ref<STRING>))  //
             | (kw<"declare"> + assign<&ast::Setter::kind>(kw<"base-uri">) +
                assign<&ast::Setter::value1>(ref<STRING>))  //
             | (kw<"declare"> + assign<&ast::Setter::kind>(kw<"construction">) +
                assign<&ast::Setter::value1>(kw<"strip", "preserve">))  //
             | (kw<"declare"> + assign<&ast::Setter::kind>(kw<"ordering">) +
                assign<&ast::Setter::value1>(kw<"ordered", "unordered">))  //
             | (kw<"declare"> + kw<"default"> + kw<"order"> +
                assign<&ast::Setter::kind>(kw<"empty">) +
                assign<&ast::Setter::value1>(kw<"greatest", "least">))  //
             | (kw<"declare"> +
                assign<&ast::Setter::kind>(kw<"copy-namespaces">) +
                assign<&ast::Setter::value1>(kw<"preserve", "no-preserve">) +
                lit<","> +
                assign<&ast::Setter::value2>(kw<"inherit", "no-inherit">))> {};

  struct DfPropertyName
      : rule<kw<"decimal-separator", "grouping-separator", "infinity",
                "minus-sign", "NaN", "percent", "per-mille", "zero-digit",
                "digit", "pattern-separator", "exponent-separator">> {};

  struct DecimalFormatProperty
      : rule<assign<&ast::DecimalFormatProperty::name>(ref<DfPropertyName>) +
             lit<"="> +
             assign<&ast::DecimalFormatProperty::value>(ref<STRING>)> {};

  struct DecimalFormatDecl
      : rule<(kw<"declare"> + kw<"decimal-format"> +
              assign<&ast::DecimalFormatDecl::name>(ref<EqName>) +
              many(append<&ast::DecimalFormatDecl::properties>(
                  ref<DecimalFormatProperty>)))  //
             | (kw<"declare"> +
                flag<&ast::DecimalFormatDecl::isDefault>(kw<"default">) +
                kw<"decimal-format"> +
                many(append<&ast::DecimalFormatDecl::properties>(
                    ref<DecimalFormatProperty>)))> {};

  struct NamespaceDecl
      : rule<kw<"declare"> + kw<"namespace"> +
             assign<&ast::NamespaceDecl::prefix>(ref<NCName>) + lit<"="> +
             assign<&ast::NamespaceDecl::uri>(ref<STRING>)> {};

  struct DefaultNamespaceDecl
      : rule<kw<"declare"> +
             option(flag<&ast::DefaultNamespaceDecl::fixed>(kw<"fixed">)) +
             kw<"default"> +
             (kw<"element"> |
              flag<&ast::DefaultNamespaceDecl::isFunction>(kw<"function">)) +
             kw<"namespace"> +
             assign<&ast::DefaultNamespaceDecl::uri>(ref<STRING>)> {};

  struct SchemaImport
      : rule<kw<"import"> + kw<"schema"> +
             option((kw<"namespace"> +
                     assign<&ast::SchemaImport::prefix>(ref<NCName>) +
                     lit<"=">)  //
                    |
                    (option(flag<&ast::SchemaImport::fixed>(kw<"fixed">)) +
                     flag<&ast::SchemaImport::isDefaultElement>(kw<"default">) +
                     kw<"element"> + kw<"namespace">)) +
             assign<&ast::SchemaImport::uri>(ref<STRING>) +
             option(kw<"at"> +
                    some(append<&ast::SchemaImport::locations>(ref<STRING>),
                         lit<",">))> {};

  struct ModuleImport
      : rule<kw<"import"> + kw<"module"> +
             option(kw<"namespace"> +
                    assign<&ast::ModuleImport::prefix>(ref<NCName>) +
                    lit<"=">) +
             assign<&ast::ModuleImport::uri>(ref<STRING>) +
             option(kw<"at"> +
                    some(append<&ast::ModuleImport::locations>(ref<STRING>),
                         lit<",">))> {};

  struct ContextValueDecl
      : rule<kw<"declare"> + kw<"context"> +
             ((kw<"value"> +
               option(kw<"as"> + assign<&ast::ContextValueDecl::type>(
                                     ref<SequenceType>)))  //
              | (flag<&ast::ContextValueDecl::isItem>(kw<"item">) +
                 option(kw<"as"> + assign<&ast::ContextValueDecl::type>(
                                       create<ast::SequenceType>(
                                           assign<&ast::SequenceType::itemType>(
                                               ref<ItemType>)))))) +
             ((lit<":="> +
               assign<&ast::ContextValueDecl::value>(ref<ExprSingle>))  //
              | (flag<&ast::ContextValueDecl::external>(kw<"external">) +
                 option(lit<":="> + assign<&ast::ContextValueDecl::value>(
                                        ref<ExprSingle>))))> {};

  struct VarDecl
      : rule<kw<"declare"> +
             many(append<&ast::VarDecl::annotations>(ref<Annotation>)) +
             kw<"variable"> + lit<"$"> +
             assign<&ast::VarDecl::name>(ref<EqName>) +
             option(kw<"as"> + assign<&ast::VarDecl::type>(ref<SequenceType>)) +
             ((lit<":="> + assign<&ast::VarDecl::value>(ref<ExprSingle>))  //
              | (flag<&ast::VarDecl::external>(kw<"external">) +
                 option(lit<":="> +
                        assign<&ast::VarDecl::value>(ref<ExprSingle>))))> {};

  struct ParamWithDefault
      : rule<lit<"$"> + assign<&ast::Param::name>(ref<EqName>) +
             option(kw<"as"> + assign<&ast::Param::type>(ref<SequenceType>)) +
             option(lit<":="> + assign<&ast::Param::def>(ref<ExprSingle>))> {};

  struct FunctionDecl
      : rule<kw<"declare"> +
             many(append<&ast::FunctionDecl::annotations>(ref<Annotation>)) +
             kw<"function"> + assign<&ast::FunctionDecl::name>(ref<EqName>) +
             lit<"("> +
             many(append<&ast::FunctionDecl::params>(ref<ParamWithDefault>),
                  lit<",">) +
             lit<")"> +
             option(kw<"as"> +
                    assign<&ast::FunctionDecl::returnType>(ref<SequenceType>)) +
             ((lit<"{"> + option(assign<&ast::FunctionDecl::body>(ref<Expr>)) +
               lit<"}">)  //
              | flag<&ast::FunctionDecl::external>(kw<"external">))> {};

  struct ItemTypeDecl
      : rule<kw<"declare"> +
             many(append<&ast::ItemTypeDecl::annotations>(ref<Annotation>)) +
             kw<"type"> + assign<&ast::ItemTypeDecl::name>(ref<EqName>) +
             kw<"as"> + assign<&ast::ItemTypeDecl::type>(ref<ItemType>)> {};

  struct NamedRecordTypeDecl
      : rule<kw<"declare"> +
             many(append<&ast::NamedRecordTypeDecl::annotations>(
                 ref<Annotation>)) +
             kw<"record"> +
             assign<&ast::NamedRecordTypeDecl::name>(ref<EqName>) + lit<"("> +
             many(append<&ast::NamedRecordTypeDecl::fields>(
                      ref<ExtendedFieldDecl>),
                  lit<",">) +
             lit<")">> {};

  struct OptionDecl : rule<kw<"declare"> + kw<"option"> +
                           assign<&ast::OptionDecl::name>(ref<EqName>) +
                           assign<&ast::OptionDecl::value>(ref<STRING>)> {};

  static constexpr auto PrologFirstItem =
      append<&ast::Prolog::items>(ref<DefaultNamespaceDecl>)  //
      | append<&ast::Prolog::items>(ref<Setter>)              //
      | append<&ast::Prolog::items>(ref<DecimalFormatDecl>)   //
      | append<&ast::Prolog::items>(ref<NamespaceDecl>)       //
      | append<&ast::Prolog::items>(ref<SchemaImport>)        //
      | append<&ast::Prolog::items>(ref<ModuleImport>);
  static constexpr auto PrologSecondItem =
      append<&ast::Prolog::items>(ref<ContextValueDecl>)       //
      | append<&ast::Prolog::items>(ref<VarDecl>)              //
      | append<&ast::Prolog::items>(ref<FunctionDecl>)         //
      | append<&ast::Prolog::items>(ref<ItemTypeDecl>)         //
      | append<&ast::Prolog::items>(ref<NamedRecordTypeDecl>)  //
      | append<&ast::Prolog::items>(ref<OptionDecl>);

  // `declare` before one of these words opens a declaration, never the query
  // body.
  static constexpr auto DeclarationStart =
      kw<"declare"> + kw<"variable", "function", "type", "record", "option",
                         "context", "namespace", "default">;
  struct Prolog : rule<many(PrologFirstItem + lit<";">) +
                       many(PrologSecondItem + lit<";">) + !DeclarationStart> {
  };

  // ---- module / query list --------------------------------------------

  struct LibraryModule
      : rule<kw<"module"> + kw<"namespace"> +
             assign<&ast::LibraryModule::prefix>(ref<NCName>) + lit<"="> +
             assign<&ast::LibraryModule::uri>(ref<STRING>) + lit<";"> +
             assign<&ast::LibraryModule::prolog>(ref<Prolog>)> {};

  struct MainModule : rule<assign<&ast::MainModule::prolog>(ref<Prolog>) +
                           assign<&ast::MainModule::body>(ref<Expr>)> {};

  struct Module
      : rule<option(kw<"xquery"> +
                    ((kw<"encoding"> +
                      assign<&ast::Module::encoding>(ref<STRING>))  //
                     | (kw<"version"> +
                        assign<&ast::Module::version>(ref<STRING>) +
                        option(kw<"encoding"> +
                               assign<&ast::Module::encoding>(ref<STRING>)))) +
                    lit<";">) +
             (assign<&ast::Module::library>(ref<LibraryModule>)  //
              | assign<&ast::Module::main>(ref<MainModule>))> {};

  struct QueryList : rule<append<&ast::QueryList::modules>(ref<Module>) +
                          many((lit<";"> | lit<"%%%">)+option(
                              append<&ast::QueryList::modules>(ref<Module>)))> {
  };

  using entry = QueryList;
  using ignored = WS;
  using hidden = list<COMMENT>;
};

}  // namespace xquery
