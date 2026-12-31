// The xpath language: its grammar. XPath 3.1 is one expression grammar --
// no modules, no prolog, just `expr`. A document here is one or more
// `expr;`.
#pragma once

#include <cstdint>
#include <string>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "xpath/ast.hpp"

namespace xpath {

inline constexpr auto unquote_str = [](std::string_view t) -> std::string {
  if (t.size() < 2) return {};
  const char q = t.front();
  const std::string_view body = t.substr(1, t.size() - 2);
  if (body.find(q) == std::string_view::npos) return std::string(body);
  std::string out;
  out.reserve(body.size());
  for (std::size_t i = 0; i < body.size(); ++i) {
    out += body[i];
    if (body[i] == q) ++i;
  }
  return out;
};

struct Xpath : cursiv::GrammarSpec {
  static constexpr auto Scalar = cr<R"(\x00-\u{10FFFF})">;
  // Xpath's NCName is XML's Name production without the colon, which QName
  // spells separately.
  static constexpr auto NameStartChar =
      cr<"A-Z_a-zÀ-ÖØ-öø-˿Ͱ-ͽͿ-῿‌-‍⁰-↏Ⰰ-⿯、-퟿豈-﷏ﷰ-�𐀀-"
         "󯿿">;
  static constexpr auto NameContChar =
      cr<"A-Z_a-zÀ-ÖØ-öø-˿Ͱ-ͽͿ-῿‌-‍⁰-↏Ⰰ-⿯、-퟿豈-﷏ﷰ-�𐀀-󯿿0-9.·̀-ͯ‿-"
         "⁀-">;

  // A name's own continuation class, not `w`: `following-sibling` must lex
  // as one name, so a keyword guarded by the default `w` boundary would
  // wrongly claim its hyphenated prefix.
  static constexpr auto word_boundary = NameContChar;

  struct WS : terminal<some(s)> {};
  struct COMMENT
      : terminal<lit<"(:"> +
                 many(ref<COMMENT> | (!lit<"(:"> + !lit<":)"> + Scalar)) +
                 lit<":)">> {};

  struct NCName : terminal<NameStartChar + many(NameContChar)> {};
  struct QName
      : terminal<NameStartChar + many(NameContChar) +
                 option(lit<":"> + NameStartChar + many(NameContChar))> {};
  static constexpr auto BracedURI =
      lit<"Q"> + lit<"{"> + many(~(cr<"{}"> | ~Scalar)) + lit<"}">;
  struct BracedURILiteral : terminal<BracedURI> {};
  struct URIQualifiedName
      : terminal<BracedURI + ref<NCName>> {};

  struct IntegerLiteral : terminal<some(d)> {};
  struct UINT_TEXT : terminal<some(d)> {};
  static constexpr auto DecimalBody =
      (lit<"."> + some(d)) | (some(d) + lit<"."> + many(d));
  struct DecimalLiteral : terminal<DecimalBody> {};
  struct DoubleLiteral : terminal<((lit<"."> + some(d)) |
                                   (some(d) + option(lit<"."> + many(d)))) +
                                  cr<"eE"> + option(cr<"+-">) + some(d)> {};

  static constexpr auto dq_body = lit<"\"\""> | ~(cr<R"(")"> | ~Scalar);
  static constexpr auto sq_body = lit<"''"> | ~(cr<"'"> | ~Scalar);
  struct STRING
      : terminal<as<unquote_str>((lit<"\""> + many(dq_body) + lit<"\"">) |
                                 (lit<"'"> + many(sq_body) + lit<"'">))> {};

  // The recursive core: expressions and their arguments reach path steps,
  // which reach postfix expressions, which reach primary expressions, which
  // reach expressions again through parentheses, calls and constructors.
  struct Expr;
  struct ExprSingle;
  struct ParenExpr;

  // ---------------------------------------------------------------- eqname

  // EQName also admits every keyword below: the spec's own grammar omits
  // them, but the spec text (and every implementation) reads them as names.
  struct EqName
      : rule<ref<QName> | ref<URIQualifiedName> |
             kw<"ancestor", "ancestor-or-self", "and", "array", "as",
                "attribute", "cast", "castable", "child", "comment",
                "descendant", "descendant-or-self", "div", "document-node",
                "element", "else", "empty-sequence", "eq", "every", "except",
                "following", "following-sibling", "for", "function", "ge", "gt",
                "idiv", "if", "in", "instance", "intersect", "is", "item", "le",
                "let", "lt", "map", "mod", "namespace", "namespace-node", "ne",
                "node", "of", "or", "parent", "preceding", "preceding-sibling",
                "processing-instruction", "return", "satisfies",
                "schema-attribute", "schema-element", "self", "some", "text",
                "then", "treat", "union">> {};

  // ----------------------------------------------------------------- types

  struct ItemType;

  struct OccurrenceIndicator : rule<lit<"?"> | lit<"*"> | lit<"+">> {};

  struct AnyKindTest
      : rule<assign<&ast::ItemType::name>(kw<"node">) + lit<"("> + lit<")">> {};
  struct TextTest
      : rule<assign<&ast::ItemType::name>(kw<"text">) + lit<"("> + lit<")">> {};
  struct CommentTest : rule<assign<&ast::ItemType::name>(kw<"comment">) +
                            lit<"("> + lit<")">> {};
  struct NamespaceNodeTest
      : rule<assign<&ast::ItemType::name>(kw<"namespace-node">) + lit<"("> +
             lit<")">> {};
  struct PITest
      : rule<assign<&ast::ItemType::name>(kw<"processing-instruction">) +
             lit<"("> +
             option(append<&ast::ItemType::names>(ref<NCName> | ref<STRING>)) +
             lit<")">> {};

  struct AttribNameOrWildcard : rule<ref<EqName> | lit<"*">> {};
  struct AttributeTest
      : rule<assign<&ast::ItemType::name>(kw<"attribute">) + lit<"("> +
             option(append<&ast::ItemType::names>(ref<AttribNameOrWildcard>) +
                    option(lit<","> +
                           assign<&ast::ItemType::typeName>(ref<EqName>))) +
             lit<")">> {};
  struct SchemaAttributeTest
      : rule<assign<&ast::ItemType::name>(kw<"schema-attribute">) + lit<"("> +
             append<&ast::ItemType::names>(ref<EqName>) + lit<")">> {};

  struct ElementNameOrWildcard : rule<ref<EqName> | lit<"*">> {};
  struct ElementTest
      : rule<assign<&ast::ItemType::name>(kw<"element">) + lit<"("> +
             option(append<&ast::ItemType::names>(ref<ElementNameOrWildcard>) +
                    option(lit<","> +
                           assign<&ast::ItemType::typeName>(ref<EqName>) +
                           option(flag<&ast::ItemType::nillable>(lit<"?">)))) +
             lit<")">> {};
  struct SchemaElementTest
      : rule<assign<&ast::ItemType::name>(kw<"schema-element">) + lit<"("> +
             append<&ast::ItemType::names>(ref<EqName>) + lit<")">> {};

  struct DocumentTest
      : rule<assign<&ast::ItemType::name>(kw<"document-node">) + lit<"("> +
             option(assign<&ast::ItemType::inner>(ref<ElementTest> |
                                                  ref<SchemaElementTest>)) +
             lit<")">> {};

  struct KindTest
      : rule<ref<DocumentTest> | ref<ElementTest> | ref<AttributeTest> |
             ref<SchemaElementTest> | ref<SchemaAttributeTest> | ref<PITest> |
             ref<CommentTest> | ref<TextTest> | ref<NamespaceNodeTest> |
             ref<AnyKindTest>> {};

  struct AnyItemTest
      : rule<assign<&ast::ItemType::name>(kw<"item">) + lit<"("> + lit<")">> {};
  struct AtomicOrUnionType : rule<assign<&ast::ItemType::name>(ref<EqName>)> {};

  struct SequenceType;

  struct AnyFunctionTest : rule<assign<&ast::ItemType::name>(kw<"function">) +
                                lit<"("> + lit<"*"> + lit<")">> {};
  struct TypedFunctionTest
      : rule<assign<&ast::ItemType::name>(kw<"function">) + lit<"("> +
             many(append<&ast::ItemType::params>(ref<SequenceType>), lit<",">) +
             lit<")"> + kw<"as"> +
             assign<&ast::ItemType::returnType>(ref<SequenceType>)> {};
  struct FunctionTest : rule<ref<TypedFunctionTest> | ref<AnyFunctionTest>> {};

  struct AnyMapTest : rule<assign<&ast::ItemType::name>(kw<"map">) + lit<"("> +
                           lit<"*"> + lit<")">> {};
  struct TypedMapTest
      : rule<assign<&ast::ItemType::name>(kw<"map">) + lit<"("> +
             assign<&ast::ItemType::typeName>(ref<EqName>) + lit<","> +
             append<&ast::ItemType::params>(ref<SequenceType>) + lit<")">> {};
  struct MapTest : rule<ref<TypedMapTest> | ref<AnyMapTest>> {};

  struct AnyArrayTest : rule<assign<&ast::ItemType::name>(kw<"array">) +
                             lit<"("> + lit<"*"> + lit<")">> {};
  struct TypedArrayTest
      : rule<assign<&ast::ItemType::name>(kw<"array">) + lit<"("> +
             append<&ast::ItemType::params>(ref<SequenceType>) + lit<")">> {};
  struct ArrayTest : rule<ref<TypedArrayTest> | ref<AnyArrayTest>> {};

  struct ParenthesizedItemType
      : rule<lit<"("> + assign<&ast::ItemType::inner>(ref<ItemType>) +
             lit<")">> {};

  struct ItemType : rule<ref<KindTest> | ref<AnyItemTest> | ref<FunctionTest> |
                         ref<MapTest> | ref<ArrayTest> |
                         ref<AtomicOrUnionType> | ref<ParenthesizedItemType>> {
  };

  struct SequenceType
      : rule<(flag<&ast::SequenceType::emptySequence>(kw<"empty-sequence">) +
              lit<"("> + lit<")">) |
             (assign<&ast::SequenceType::itemType>(ref<ItemType>) +
              option(assign<&ast::SequenceType::occurrence>(
                  ref<OccurrenceIndicator>)))> {};

  struct SingleType : rule<assign<&ast::SingleType::name>(ref<EqName>) +
                           option(flag<&ast::SingleType::optional>(lit<"?">))> {
  };

  // --------------------------------------------------------- node tests

  struct NameTest
      : rule<ref<EqName> | lit<"*"> | (ref<NCName> + lit<":*">) |
             (lit<"*:"> + ref<NCName>) | (ref<BracedURILiteral> + lit<"*">)> {};

  struct NodeTest : rule<assign<&ast::NodeTest::kind>(ref<KindTest>) |
                         assign<&ast::NodeTest::name>(ref<NameTest>)> {};

  struct ForwardAxisWord
      : rule<kw<"child", "descendant-or-self", "descendant", "attribute",
                "self", "following-sibling", "following", "namespace">> {};
  struct ReverseAxisWord : rule<kw<"parent", "ancestor-or-self", "ancestor",
                                   "preceding-sibling", "preceding">> {};

  static constexpr auto PredicateListFrag =
      many(lit<"["> + append<&ast::AxisStep::predicates>(ref<Expr>) + lit<"]">);

  struct AxisStep
      : rule<(assign<&ast::AxisStep::axis>(ref<ForwardAxisWord>) + lit<"::"> +
              assign<&ast::AxisStep::test>(ref<NodeTest>) + PredicateListFrag) |
             (option(assign<&ast::AxisStep::axis>(lit<"@">)) +
              assign<&ast::AxisStep::test>(ref<NodeTest>) + PredicateListFrag) |
             (assign<&ast::AxisStep::axis>(ref<ReverseAxisWord>) + lit<"::"> +
              assign<&ast::AxisStep::test>(ref<NodeTest>) + PredicateListFrag) |
             (assign<&ast::AxisStep::axis>(lit<"..">) + PredicateListFrag)> {};

  // ------------------------------------------------------------ postfix

  struct ArgPlaceholder : rule<create<ast::ArgPlaceholder> + lit<"?">> {};
  struct Argument : rule<ref<ArgPlaceholder> | ref<ExprSingle>> {};
  struct Arguments
      : rule<lit<"("> +
             many(append<&ast::Arguments::positional>(ref<Argument>),
                  lit<",">) +
             lit<")">> {};

  struct KeySpecifier : rule<assign<&ast::Lookup::key>(ref<NCName>) |
                             assign<&ast::Lookup::key>(ref<UINT_TEXT>) |
                             assign<&ast::Lookup::keyExpr>(ref<ParenExpr>) |
                             flag<&ast::Lookup::wildcard>(lit<"*">)> {};
  struct Lookup : rule<lit<"?"> + ref<KeySpecifier>> {};

  struct VarRef : rule<lit<"$"> + assign<&ast::VarRef::name>(ref<EqName>)> {};

  struct ParenExpr
      : rule<lit<"("> + option(assign<&ast::ParenExpr::body>(ref<Expr>)) +
             lit<")">> {};

  struct ContextItemExpr : rule<create<ast::ContextItemExpr> + lit<".">> {};

  // A name this grammar may not read as a call: elsewhere in this same step
  // position it introduces a kind test, `if`, or a constructor, and a call
  // to a function of that name would be indistinguishable from it.
  static constexpr auto ReservedFunctionName =
      kw<"array", "attribute", "comment", "document-node", "element",
         "empty-sequence", "function", "if", "item", "map", "namespace-node",
         "node", "processing-instruction", "schema-attribute", "schema-element",
         "text">;

  struct FunctionCall
      : rule<!ReservedFunctionName + assign<&ast::CallExpr::name>(ref<EqName>) +
             assign<&ast::CallExpr::args>(ref<Arguments>)> {};

  struct NamedFunctionRef
      : rule<assign<&ast::NamedFunctionRef::name>(ref<EqName>) + lit<"#"> +
             assign<&ast::NamedFunctionRef::arity>(ref<IntegerLiteral>)> {};

  struct Param
      : rule<lit<"$"> + assign<&ast::Param::name>(ref<EqName>) +
             option(kw<"as"> + assign<&ast::Param::type>(ref<SequenceType>))> {
  };

  struct InlineFunctionExpr
      : rule<kw<"function"> + lit<"("> +
             many(append<&ast::InlineFunctionExpr::params>(ref<Param>),
                  lit<",">) +
             lit<")"> +
             option(kw<"as"> + assign<&ast::InlineFunctionExpr::returnType>(
                                   ref<SequenceType>)) +
             lit<"{"> +
             option(assign<&ast::InlineFunctionExpr::body>(ref<Expr>)) +
             lit<"}">> {};

  struct FunctionItemExpr
      : rule<ref<NamedFunctionRef> | ref<InlineFunctionExpr>> {};

  struct MapEntry
      : rule<assign<&ast::MapEntry::key>(ref<ExprSingle>) + lit<":"> +
             assign<&ast::MapEntry::value>(ref<ExprSingle>)> {};
  struct MapConstructor
      : rule<kw<"map"> + lit<"{"> +
             many(append<&ast::MapConstructor::entries>(ref<MapEntry>),
                  lit<",">) +
             lit<"}">> {};

  struct ArrayConstructor
      : rule<(lit<"["> +
              many(append<&ast::ArrayConstructor::items>(ref<ExprSingle>),
                   lit<",">) +
              lit<"]">) |
             (flag<&ast::ArrayConstructor::curly>(kw<"array">) + lit<"{"> +
              option(assign<&ast::ArrayConstructor::body>(ref<Expr>)) +
              lit<"}">)> {};

  struct NumericLiteral
      : rule<assign<&ast::IntegerLit::raw>(ref<IntegerLiteral>) |
             assign<&ast::DecimalLit::raw>(ref<DecimalLiteral>) |
             assign<&ast::DoubleLit::raw>(ref<DoubleLiteral>)> {};
  struct Literal : rule<ref<NumericLiteral> |
                        assign<&ast::StringLit::value>(ref<STRING>)> {};

  struct PrimaryExpr
      : rule<ref<Literal> | ref<VarRef> | ref<ParenExpr> |
             ref<ContextItemExpr> | ref<FunctionCall> | ref<FunctionItemExpr> |
             ref<MapConstructor> | ref<ArrayConstructor> | ref<Lookup>> {};

  static constexpr auto PostfixSuffixAlt =
      (lit<"["> + append<&ast::PostfixExpr::suffixes>(ref<Expr>) + lit<"]">) |
      append<&ast::PostfixExpr::suffixes>(ref<Arguments>) |
      append<&ast::PostfixExpr::suffixes>(ref<Lookup>);

  // No suffix: adopt PrimaryExpr's own node as-is, so a bare literal
  // surfaces as itself and not wrapped in an empty PostfixExpr.
  struct PostfixExprRule
      : rule<(assign<&ast::PostfixExpr::base>(ref<PrimaryExpr>) +
              some(PostfixSuffixAlt)) |
             ref<PrimaryExpr>> {};

  struct StepExpr : rule<ref<PostfixExprRule> | ref<AxisStep>> {};

  // ---------------------------------------------------------------- paths

  struct RelativePathExpr
      : infix<StepExpr, ast::BinaryExpr,
              left(as<ast::BinOp::path_child>(lit<"/">) |
                   as<ast::BinOp::path_descendant>(lit<"//">))> {};

  struct PathExpr
      : rule<(flag<&ast::AbsolutePathExpr::doubleSlash>(lit<"//">) +
              assign<&ast::AbsolutePathExpr::rest>(ref<RelativePathExpr>)) |
             (lit<"/"> + option(assign<&ast::AbsolutePathExpr::rest>(
                             ref<RelativePathExpr>))) |
             ref<RelativePathExpr>> {};

  struct SimpleMapExpr : infix<PathExpr, ast::BinaryExpr,
                               left(as<ast::BinOp::simple_map>(lit<"!">))> {};

  struct UnaryExpr : rule<(assign<&ast::UnaryExpr::op>(lit<"-"> | lit<"+">) +
                           assign<&ast::UnaryExpr::operand>(ref<UnaryExpr>)) |
                          ref<SimpleMapExpr>> {};

  // ---------------------------------------------------------------- arrow

  struct ArrowStep
      : rule<lit<"=>"> +
             (assign<&ast::ArrowStep::name>(ref<EqName>) |
              assign<&ast::ArrowStep::target>(ref<VarRef> | ref<ParenExpr>)) +
             assign<&ast::ArrowStep::args>(ref<Arguments>)> {};

  struct ArrowExpr
      : rule<create<ast::ArrowExpr>(
                 assign<&ast::ArrowExpr::base>(ref<UnaryExpr>) +
                 some(append<&ast::ArrowExpr::steps>(ref<ArrowStep>))) |
             ref<UnaryExpr>> {};

  // --------------------------------------------------- the precedence ladder

  struct CastExpr : rule<ref<ArrowExpr> +
                         option(nest<&ast::CastExpr::operand>(
                             kw<"cast"> + kw<"as"> +
                             assign<&ast::CastExpr::type>(ref<SingleType>)))> {
  };

  struct CastableExpr
      : rule<ref<CastExpr> +
             option(nest<&ast::CastableExpr::operand>(
                 kw<"castable"> + kw<"as"> +
                 assign<&ast::CastableExpr::type>(ref<SingleType>)))> {};

  struct TreatExpr
      : rule<ref<CastableExpr> +
             option(nest<&ast::TreatExpr::operand>(
                 kw<"treat"> + kw<"as"> +
                 assign<&ast::TreatExpr::type>(ref<SequenceType>)))> {};

  struct InstanceOfExpr
      : rule<ref<TreatExpr> +
             option(nest<&ast::InstanceOfExpr::operand>(
                 kw<"instance"> + kw<"of"> +
                 assign<&ast::InstanceOfExpr::type>(ref<SequenceType>)))> {};

  static constexpr auto CompareOp =
      as<ast::BinOp::value_eq>(kw<"eq">) | as<ast::BinOp::value_ne>(kw<"ne">) |
      as<ast::BinOp::value_lt>(kw<"lt">) | as<ast::BinOp::value_le>(kw<"le">) |
      as<ast::BinOp::value_gt>(kw<"gt">) | as<ast::BinOp::value_ge>(kw<"ge">) |
      as<ast::BinOp::eq>(lit<"=">) | as<ast::BinOp::ne>(lit<"!=">) |
      as<ast::BinOp::le>(lit<"<=">) | as<ast::BinOp::lt>(lit<"<">) |
      as<ast::BinOp::ge>(lit<">=">) | as<ast::BinOp::gt>(lit<">">) |
      as<ast::BinOp::node_is>(kw<"is">) |
      as<ast::BinOp::node_precedes>(lit<"<<">) |
      as<ast::BinOp::node_follows>(lit<">>">);

  // The binary levels, from union and intersection up to `or`; `to` and the
  // comparisons do not chain.
  struct OrExpr
      : infix<InstanceOfExpr, ast::BinaryExpr,
              levels(left(as<ast::BinOp::intersect>(kw<"intersect">) |
                          as<ast::BinOp::except>(kw<"except">)),
                     left(as<ast::BinOp::union_>(lit<"|">) |
                          as<ast::BinOp::union_>(kw<"union">)),
                     left(as<ast::BinOp::mul>(lit<"*">) |
                          as<ast::BinOp::div_>(kw<"div">) |
                          as<ast::BinOp::idiv>(kw<"idiv">) |
                          as<ast::BinOp::mod>(kw<"mod">)),
                     left(as<ast::BinOp::add>(lit<"+">) |
                          as<ast::BinOp::sub>(lit<"-">)),
                     nonassoc(as<ast::BinOp::to>(kw<"to">)),
                     left(as<ast::BinOp::concat>(lit<"||">)),
                     nonassoc(CompareOp), left(as<ast::BinOp::and_>(kw<"and">)),
                     left(as<ast::BinOp::or_>(kw<"or">)))> {};

  // ------------------------------------------------------------ flow control

  struct IfExpr
      : rule<kw<"if"> + lit<"("> + assign<&ast::IfExpr::cond>(ref<Expr>) +
             lit<")"> + kw<"then"> +
             assign<&ast::IfExpr::thenBranch>(ref<ExprSingle>) + kw<"else"> +
             assign<&ast::IfExpr::elseBranch>(ref<ExprSingle>)> {};

  struct QuantifierBinding
      : rule<lit<"$"> + assign<&ast::QuantifierBinding::name>(ref<EqName>) +
             kw<"in"> +
             assign<&ast::QuantifierBinding::source>(ref<ExprSingle>)> {};
  struct QuantifiedExpr
      : rule<create<ast::QuantifiedExpr>(
            (flag<&ast::QuantifiedExpr::every>(kw<"every">) |
             kw<"some">)+append<&ast::QuantifiedExpr::
                                    bindings>(ref<QuantifierBinding>) +
            many(lit<","> + append<&ast::QuantifiedExpr::bindings>(
                                ref<QuantifierBinding>)) +
            kw<"satisfies"> +
            assign<&ast::QuantifiedExpr::predicate>(ref<ExprSingle>))> {};

  struct LetBinding
      : rule<lit<"$"> + assign<&ast::LetBinding::name>(ref<EqName>) +
             lit<":="> + assign<&ast::LetBinding::value>(ref<ExprSingle>)> {};
  struct LetExpr
      : rule<kw<"let"> +
             some(append<&ast::LetExpr::bindings>(ref<LetBinding>), lit<",">) +
             kw<"return"> + assign<&ast::LetExpr::result>(ref<ExprSingle>)> {};

  struct ForBinding
      : rule<lit<"$"> + assign<&ast::ForBinding::name>(ref<EqName>) + kw<"in"> +
             assign<&ast::ForBinding::source>(ref<ExprSingle>)> {};
  struct ForExpr
      : rule<kw<"for"> +
             some(append<&ast::ForExpr::bindings>(ref<ForBinding>), lit<",">) +
             kw<"return"> + assign<&ast::ForExpr::result>(ref<ExprSingle>)> {};

  struct ExprSingle : rule<ref<ForExpr> | ref<LetExpr> | ref<QuantifiedExpr> |
                           ref<IfExpr> | ref<OrExpr>> {};

  struct Expr : rule<some(append<&ast::SequenceExpr::items>(ref<ExprSingle>),
                          lit<",">)> {};

  // -------------------------------------------------------------- document

  // `;`-separated so the corpus's own multi-expression test files parse,
  // the trailing `;` optional so a single bare expression -- the spec's own
  // language -- parses too.
  struct Document : rule<some(append<&ast::Document::expressions>(ref<Expr>),
                              lit<";">, trailing)> {};

  using entry = Document;
  using ignored = list<WS, COMMENT>;
};

}  // namespace xpath
