#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "rego/StringValue.hpp"
#include "rego/ast.hpp"

namespace rego {

inline constexpr auto null_value = [](std::string_view) {
  return std::monostate{};
};

struct Rego : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct COMMENT : terminal<lit<"#"> + many(cr<R"(^\n)">)> {};
  static constexpr auto reserved =
      kw<"package", "import", "as", "default", "else", "not", "some", "with",
         "true", "false", "null">;
  struct NAME : terminal<!reserved + cr<"a-zA-Z_"> + many(w | uc::Nd)> {};
  struct NUMBER : terminal<((some(d) + option(lit<"."> + some(d))) |
                            (lit<"."> + some(d))) +
                           option(cr<"eE"> + option(cr<"+-">) + some(d))> {};
  static constexpr auto Escape =
      lit<"\\"> +
      (cr<R"(\\/bfnrt")"> | (lit<"u"> + repeat<4>(cr<"0-9a-fA-F">)));
  struct STRING
      : terminal<as<unescape_string>(
            (lit<"\""> + many(Escape | cr<R"(^"\\\x00-\x1f)">) + lit<"\"">) |
            (lit<"`"> + many(cr<"^`">) + lit<"`">))> {};
  struct BOOL : terminal<as<bool>(kw<"true", "false">)> {};
  struct NULLK : terminal<as<null_value>(kw<"null">)> {};
  struct EQOPER : terminal<lit<":="> | lit<"=">> {};
  struct RELOP : terminal<lit<"=="> | lit<"!="> | lit<"<="> | lit<">="> |
                          lit<">"> | lit<"<">> {};
  struct FACTOROP : terminal<lit<"*"> | lit<"/"> | lit<"%">> {};
  struct ARITHOP : terminal<lit<"+"> | lit<"-">> {};

  struct Atom;
  struct Primary;
  struct Ref;
  struct ArrayCompr;
  struct SetCompr;
  struct ObjectCompr;
  struct Object;
  struct Array;
  struct Set;
  struct Query;
  struct RuleBody;
  struct Rule;
  struct FullExpression;
  static constexpr auto Name = ref<NAME> | kw<"if", "contains", "in", "every">;
  static constexpr auto PathName = Name | reserved;
  static constexpr auto HeadName =
      Name | (reserved + gap::none + &(lit<"."> | lit<"[">));

  struct Number : rule<assign<&ast::NumberLiteral::text>(ref<NUMBER>)> {};
  static constexpr auto Scalar =
      ref<Number> | ref<STRING> | ref<BOOL> | ref<NULLK>;
  struct ScalarRule
      : rule<option(assign<&ast::ScalarTerm::sign>(ref<ARITHOP>)) +
             assign<&ast::ScalarTerm::value>(Scalar)> {};
  struct Relation
      : infix<Atom, ast::BinaryExpr,
              levels(left(ref<FACTOROP>), left(ref<ARITHOP>), left(lit<"&">),
                     left(lit<"|">), left(ref<RELOP>))> {};
  struct Expression : infix<Relation, ast::BinaryExpr, left(kw<"in">)> {};

  template <auto Member>
  static constexpr auto part =
      (lit<"."> + gap::none + append<Member>(PathName)) |
      (lit<"["> + append<Member>(ref<Expression>) + lit<"]">);
  struct NameRule : rule<assign<&ast::Ref::name>(HeadName)> {};
  struct Ref : rule<assign<&ast::Ref::name>(Name) +
                    many(gap::none + part<&ast::Ref::parts>)> {};
  static constexpr auto callSuffix =
      lit<"("> +
      many(append<&ast::Call::args>(ref<Expression>), lit<",">, trailing) +
      lit<")">;
  struct Atom : rule<ref<Primary> +
                     many(nest<&ast::Call::target>(gap::none + callSuffix) |
                          nest<&ast::AccessExpr::target>(
                              gap::none + part<&ast::AccessExpr::parts>))> {};
  struct Primary
      : rule<(lit<"("> + ref<FullExpression> + lit<")">) | ref<ArrayCompr> |
             ref<ObjectCompr> | ref<SetCompr> | ref<Object> | ref<Array> |
             ref<Set> | ref<ScalarRule> | ref<NameRule>> {};

  struct ArrayCompr
      : rule<lit<"["> + assign<&ast::ArrayCompr::item>(ref<Atom>) + lit<"|"> +
             assign<&ast::ArrayCompr::body>(ref<Query>) + lit<"]">> {};
  struct SetCompr
      : rule<lit<"{"> + assign<&ast::SetCompr::item>(ref<Atom>) + lit<"|"> +
             assign<&ast::SetCompr::body>(ref<Query>) + lit<"}">> {};
  struct ObjectCompr
      : rule<lit<"{"> + assign<&ast::ObjectCompr::key>(ref<Atom>) + lit<":"> +
             assign<&ast::ObjectCompr::value>(ref<Atom>) + lit<"|"> +
             assign<&ast::ObjectCompr::body>(ref<Query>) + lit<"}">> {};
  struct ObjectItem
      : rule<assign<&ast::ObjectItem::key>(ref<Expression>) + lit<":"> +
             assign<&ast::ObjectItem::value>(ref<Expression>)> {};
  struct Object : rule<lit<"{"> +
                       many(append<&ast::ObjectLit::items>(ref<ObjectItem>),
                            lit<",">, trailing) +
                       lit<"}">> {};
  struct Array : rule<lit<"["> +
                      many(append<&ast::ArrayLit::items>(ref<Expression>),
                           lit<",">, leading, trailing) +
                      lit<"]">> {};
  struct Set : rule<(lit<"set("> + create<ast::SetLit> + lit<")">) |
                    (lit<"{"> +
                     some(append<&ast::SetLit::items>(ref<Expression>),
                          lit<",">, trailing) +
                     lit<"}">)> {};

  struct FullExpression
      : rule<ref<Expression> +
             option(nest<&ast::MembershipExpr::key>(
                 lit<","> + assign<&ast::MembershipExpr::value>(ref<Relation>) +
                 kw<"in"> +
                 assign<&ast::MembershipExpr::collection>(ref<Relation>)))> {};
  struct EqTerm : rule<assign<&ast::EqTerm::op>(ref<EQOPER>) +
                       assign<&ast::EqTerm::value>(ref<Expression>)> {};
  struct LiteralExpr
      : rule<assign<&ast::LiteralExpr::first>(ref<FullExpression>) +
             many(append<&ast::LiteralExpr::rest>(ref<EqTerm>))> {};
  struct WithMod
      : rule<kw<"with"> + assign<&ast::WithMod::target>(ref<Expression>) +
             kw<"as"> + assign<&ast::WithMod::value>(ref<Expression>)> {};
  static constexpr auto LiteralBody =
      assign<&ast::Literal::expr>(ref<LiteralExpr>);
  static constexpr auto SomeBody =
      kw<"some"> +
      some(append<&ast::SomeDecl::symbols>(ref<Relation>), lit<",">) +
      option(kw<"in"> + assign<&ast::SomeDecl::collection>(ref<Expression>));
  static constexpr auto EveryBody =
      kw<"every"> +
      some(append<&ast::Every::symbols>(ref<Relation>), lit<",">) + kw<"in"> +
      assign<&ast::Every::collection>(ref<Expression>) + lit<"{"> +
      assign<&ast::Every::body>(ref<Query>) + lit<"}">;
  struct QueryItem
      : rule<option(flag<&ast::QueryItem::negated>(kw<"not">)) +
             (create<ast::SomeDecl>(SomeBody) | create<ast::Every>(EveryBody) |
              create<ast::Literal>(LiteralBody)) +
             many(append<&ast::QueryItem::withs>(ref<WithMod>))> {};
  struct Query : rule<some(append<&ast::Query::literals>(ref<QueryItem>),
                           (lit<";"> | gap::line))> {};
  struct TopQuery
      : rule<some(append<&ast::Query::literals>(ref<QueryItem>), lit<";">)> {};

  static constexpr auto bracedBody =
      lit<"{"> + assign<&ast::RuleBody::body>(ref<Query>) + lit<"}">;
  static constexpr auto ifBody =
      flag<&ast::RuleBody::hasIf>(kw<"if">) +
      (bracedBody | assign<&ast::RuleBody::body>(create<ast::Query>(
                        append<&ast::Query::literals>(ref<QueryItem>))));
  // A `{` on the line where an `else` ends is its body.
  struct RuleBody
      : rule<ifBody | bracedBody |
             (flag<&ast::RuleBody::isElse>(kw<"else">) +
              option(assign<&ast::RuleBody::op>(ref<EQOPER>) +
                     assign<&ast::RuleBody::elseValue>(ref<Expression>)) +
              (ifBody | bracedBody | gap::line | !lit<"{">))> {};
  static constexpr auto headArguments = flag<&ast::Rule::hasParams>(
      lit<"("> +
      many(append<&ast::Rule::params>(ref<Expression>), lit<",">, trailing) +
      lit<")">);
  static constexpr auto headLoose =
      assign<&ast::Rule::name>(HeadName) +
      option((some(part<&ast::Rule::parts>, gap::none) +
              option(gap::none + headArguments)) |
             headArguments);
  static constexpr auto headTight = assign<&ast::Rule::name>(HeadName) +
                                    many(gap::none + part<&ast::Rule::parts>) +
                                    option(gap::none + headArguments);
  static constexpr auto assignedHead =
      assign<&ast::Rule::op>(ref<EQOPER>) +
      assign<&ast::Rule::value>(ref<Expression>);
  static constexpr auto containsHead =
      flag<&ast::Rule::contains>(kw<"contains">) +
      assign<&ast::Rule::key>(ref<Expression>);
  static constexpr auto ruleHead =
      headLoose + option(containsHead | assignedHead);
  struct HeadLooseWithBody
      : rule<headLoose +
             ((containsHead + many(append<&ast::Rule::bodies>(ref<RuleBody>))) |
              (option(assignedHead) +
               some(append<&ast::Rule::bodies>(ref<RuleBody>))))> {};
  struct HeadTightFact : rule<headTight + option(assignedHead)> {};
  struct Rule : rule<ref<HeadLooseWithBody> | ref<HeadTightFact>> {};
  // An inline if-body belongs to its head and cannot follow a default.
  struct DefaultRule
      : rule<create<ast::DefaultRule>(kw<"default"> + ruleHead) +
             (gap::line | !(kw<"if"> + lit<"{">))> {};
  struct PackageDecl
      : rule<kw<"package"> + assign<&ast::PackageDecl::path>(ref<Ref>)> {};
  struct ImportDecl
      : rule<kw<"import"> + assign<&ast::ImportDecl::path>(ref<Ref>) +
             option(kw<"as"> + assign<&ast::ImportDecl::alias>(ref<Ref>))> {};
  struct QueryStmt
      : rule<(lit<"{"> + assign<&ast::QueryStmt::body>(ref<Query>) + lit<"}">) |
             assign<&ast::QueryStmt::body>(ref<TopQuery>)> {};
  struct Stmt : rule<ref<PackageDecl> | ref<ImportDecl> | ref<DefaultRule> |
                     ref<Rule> | ref<QueryStmt>> {};
  struct Document : rule<many(append<&ast::Document::statements>(ref<Stmt>),
                              (gap::line | !cr<"{[+-">))> {};
  using entry = Document;
  using ignored = WS;
  using hidden = list<COMMENT>;
};

}  // namespace rego
