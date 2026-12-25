// The less language: its grammar. LESS layers variables (`@x`), nesting,
// mixins and interpolation (`@{x}`) over CSS syntax.
#pragma once

#include <string>
#include <string_view>
#include <utility>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "less/ast.hpp"

namespace less {

inline constexpr auto unquote = [](std::string_view t) {
  using Result = cursiv::ConversionResult<std::string>;
  if (t.size() < 2 || (t.front() != '\'' && t.front() != '"') ||
      t.back() != t.front())
    return Result::err("A string literal needs matching quotes.");
  t = t.substr(1, t.size() - 2);
  if (t.find('\r') == std::string_view::npos) return Result::ok(std::string(t));
  std::string out;
  out.reserve(t.size());
  for (std::size_t i = 0; i < t.size(); ++i) {
    out += t[i] == '\r' ? '\n' : t[i];
    if (t[i] == '\r' && i + 1 < t.size() && t[i + 1] == '\n') ++i;
  }
  return Result::ok(std::move(out));
};

struct Less : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct SL_COMMENT : terminal<lit<"//"> + many(cr<R"(^\r\n)">)> {};
  struct ML_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};

  // '.' is a legal identifier byte: a bare class selector (`.button`) lexes
  // as one Identifier, not a DOT followed by a name.
  static constexpr auto identHead = cr<"_.a-zA-Z"> | cr<"Ā-￾">;
  static constexpr auto identCont = cr<"_.a-zA-Z0-9-"> | cr<"Ā-￾">;
  struct ID : terminal<(identHead + many(identCont)) |
                       (lit<"-"> + identHead + many(identCont))> {};

  // A number that a unit follows is its own token: no word can start there.
  static constexpr auto NumberText =
      option(cr<"+-">) + option(many(d) + lit<".">) + some(d);
  static constexpr auto UnitHead = cr<"A-Za-z_%">;
  struct NUMBER : terminal<as<double>(NumberText + !UnitHead)> {};
  struct UNIT_NUMBER : terminal<as<double>(NumberText + &UnitHead)> {};

  // Native entities.color rejects a following word/dot/#/[ so a namespace
  // lookup such as #abc[@x] reaches the mixin path instead of a color prefix.
  struct COLOR
      : terminal<lit<"#"> +
                 (repeat<8>(cr<"0-9a-fA-F">) | repeat<6>(cr<"0-9a-fA-F">) |
                  repeat<3, 4>(cr<"0-9a-fA-F">)) +
                 !cr<R"(\w.#\[)">> {};

  // Quoted values retain Less escapes; the native reader normalizes line ends.
  static constexpr auto StringEscape = lit<"\\"> + any;
  struct STRING
      : terminal<as<unquote>(
            (lit<"\""> + many(StringEscape | cr<R"(^"\\)">) + lit<"\"">) |
            (lit<"'"> + many(StringEscape | cr<R"(^'\\)">) + lit<"'">))> {};

  // Only legal right after `url(`: a state that isn't inside url() never
  // offers it, so it never competes with ID elsewhere.
  struct URL_RAW : terminal<some(cr<R"(^)\r\n;)">)> {};

  // Less accepts arbitrary ASCII unit names, with their original case.
  struct UNIT : terminal<lit<"%"> | some(cr<"A-Za-z_">)> {};

  struct ELLIPSIS : terminal<lit<"...">> {};
  struct IMPORTANT : terminal<lit<"!important">> {};

  // `*`/`/`/`%` bind tighter than `+`/`-`.
  static constexpr auto MulOp = as<ast::MathOp::times>(lit<"*">) |
                                as<ast::MathOp::div>(lit<"/">) |
                                as<ast::MathOp::mod>(lit<"%">);
  static constexpr auto AddOp =
      as<ast::MathOp::plus>(lit<"+">) | as<ast::MathOp::minus>(lit<"-">);

  static constexpr auto CompareOperator =
      as<ast::CompareOp::ge>(lit<">="> | lit<"=>">) |
      as<ast::CompareOp::le>(lit<"<="> | lit<"=<">) |
      as<ast::CompareOp::eq>(lit<"=">) | as<ast::CompareOp::lt>(lit<"<">) |
      as<ast::CompareOp::gt>(lit<">">);

  static constexpr auto AttribRelateOp =
      as<ast::AttribRelate::includes>(lit<"~=">) |
      as<ast::AttribRelate::dashmatch>(lit<"|=">) |
      as<ast::AttribRelate::prefix>(lit<"^=">) |
      as<ast::AttribRelate::suffix>(lit<"$=">) |
      as<ast::AttribRelate::substring>(lit<"*=">) |
      as<ast::AttribRelate::equals>(lit<"=">);

  static constexpr auto SelectorPrefixOp =
      as<ast::SelectorPrefix::child>(lit<">">) |
      as<ast::SelectorPrefix::sibling>(lit<"+">) |
      as<ast::SelectorPrefix::general_sibling>(lit<"~">);

  static constexpr auto ImportOptionAlt =
      as<ast::ImportOption::reference>(kw<"reference">) |
      as<ast::ImportOption::inline_>(kw<"inline">) |
      as<ast::ImportOption::less>(kw<"less">) |
      as<ast::ImportOption::css>(kw<"css">) |
      as<ast::ImportOption::once>(kw<"once">) |
      as<ast::ImportOption::multiple>(kw<"multiple">) |
      as<ast::ImportOption::optional_>(kw<"optional">);

  static constexpr auto UrlBody = ref<STRING> | ref<URL_RAW>;

  struct VARIABLE_ID : terminal<some(cr<"a-zA-Z0-9_-">)> {};
  struct Interp : rule<create<ast::Interp> + lit<"@{"> + gap::none +
                       assign<&ast::Interp::name>(ref<VARIABLE_ID>) +
                       gap::none + lit<"}">> {};

  // Dot-prefixed values are native mixin calls/lookups, not bare keywords.
  // Keep fractional dimensions out too; selectors retain their own ID.
  struct VALUE_ID : terminal<!(lit<"."> | (lit<"-."> + d)) + ref<ID>> {};
  // The digits and dashes after an interpolation, as in `@{a}-1`.
  struct NAME_TAIL : terminal<some(cr<"0-9-">)> {};
  template <class Token, auto Part>
  struct NameParts : rule<create<ast::Name> +
                          append<&ast::Name::parts>(ref<Token> | ref<Interp>) +
                          many(gap::none + append<&ast::Name::parts>(Part)) +
                          !(gap::none + (Part | lit<"@{">))> {};
  struct Name : NameParts<ID, ref<ID> | ref<Interp> | ref<NAME_TAIL>> {};
  struct ValueName : NameParts<VALUE_ID, ref<VALUE_ID> | ref<Interp>> {};

  static constexpr auto NameChar = cr<"A-Za-z0-9_-">;
  static constexpr auto NameEscape =
      lit<"\\"> +
      ((repeat<1, 6>(cr<"0-9A-Fa-f">) + option(lit<" ">)) | ~cr<"0-9A-Fa-f">);
  // A word with an escape, such as `\9` or `a\9`. It never names a function.
  struct ESCAPED_WORD : terminal<!(option(lit<"-">) + d) + many(NameChar) +
                                 some(NameEscape + many(NameChar))> {};
  struct EscapedName : rule<append<&ast::Name::parts>(ref<ESCAPED_WORD>)> {};

  struct DirectVariableName
      : rule<lit<"@"> + gap::none +
             assign<&ast::VariableName::name>(ref<VARIABLE_ID>)> {};
  struct VariableName
      : rule<lit<"@"> + gap::none +
             (assign<&ast::VariableName::inner>(ref<DirectVariableName>) |
              assign<&ast::VariableName::name>(ref<VARIABLE_ID>))> {};

  struct CommandStatement;
  struct Block;
  struct ArgumentValue;
  struct ArgumentValueList;
  struct NamespaceValue;
  struct VariableLookup;
  struct ValueMixinCall;

  // True when the character just before the next token is a space: a comment
  // alone does not separate two items.
  static constexpr auto SpaceBefore = gap::is(many(any) + cr<R"( \t\r\n)">);

  struct Measurement
      : rule<(assign<&ast::Measurement::value>(ref<NUMBER>) |
              (assign<&ast::Measurement::value>(ref<UNIT_NUMBER>) +
               assign<&ast::Measurement::unit>(ref<UNIT>))) +
             option(flag<&ast::Measurement::important>(ref<IMPORTANT>))> {};

  struct ColorLit : rule<assign<&ast::ColorLit::value>(ref<COLOR>)> {};
  struct StringLit : rule<option(flag<&ast::StringLit::escaped>(lit<"~">)) +
                          assign<&ast::StringLit::value>(ref<STRING>)> {};

  struct UrlLit : rule<kw<"url"> + lit<"("> +
                       assign<&ast::UrlLit::value>(UrlBody) + lit<")">> {};

  struct FuncCall
      : rule<assign<&ast::FuncCall::name>(ref<ValueName>) + lit<"("> +
             option(
                 (append<&ast::FuncCall::argumentGroups>(
                      ref<ArgumentValueList>) +
                  some(lit<";"> + option(append<&ast::FuncCall::argumentGroups>(
                                      ref<ArgumentValueList>)))) |
                 some(append<&ast::FuncCall::args>(ref<ArgumentValue>),
                      lit<",">)) +
             lit<")">> {};

  struct IdentValue
      : rule<assign<&ast::IdentValue::name>(ref<ValueName> | ref<EscapedName>) +
             option(flag<&ast::IdentValue::important>(ref<IMPORTANT>))> {};

  struct VarValue
      : rule<assign<&ast::VarValue::name>(ref<VariableName>) +
             option(flag<&ast::VarValue::important>(ref<IMPORTANT>))> {};

  struct ParenExpr
      : rule<lit<"("> + assign<&ast::ParenExpr::value>(ref<CommandStatement>) +
             lit<")">> {};

  struct Negative
      : rule<lit<"-"> + gap::none +
             assign<&ast::Negative::value>(ref<VariableLookup> | ref<VarValue> |
                                           ref<ParenExpr>)> {};

  static constexpr auto ExpressionAlt =
      ref<Measurement> | ref<FuncCall> | ref<IdentValue> | ref<ColorLit> |
      ref<StringLit> | ref<UrlLit> | ref<NamespaceValue> | ref<ValueMixinCall> |
      ref<VarValue> | ref<ParenExpr>;

  // Behind another item, a `-` negates only after a space: `3 -@x`.
  static constexpr auto MulItems =
      append<&ast::MulTerm::items>(ExpressionAlt | ref<Negative>) +
      many(append<&ast::MulTerm::items>(ExpressionAlt) |
           (SpaceBefore + append<&ast::MulTerm::items>(ref<Negative>)));
  struct MulTerm : rule<MulItems> {};
  struct MulTail : rule<assign<&ast::MulTerm::op>(MulOp) + MulItems> {};

  struct MulExpr
      : rule<create<ast::MulExpr> + append<&ast::MulExpr::terms>(ref<MulTerm>) +
             many(append<&ast::MulExpr::terms>(ref<MulTail>))> {};

  struct AddTerm : rule<assign<&ast::AddTerm::operand>(ref<MulExpr>)> {};
  // `3 --@x` does not subtract: after a space, the sign needs one behind it.
  struct AddTail
      : rule<!(SpaceBefore + AddOp + !gap::is(cr<R"( \t\r\n)"> + many(any)) +
               lit<"-", &cr<"@(">>)+assign<&ast::AddTerm::op>(AddOp) +
             assign<&ast::AddTerm::operand>(ref<MulExpr>)> {};

  struct CommandStatement
      : rule<create<ast::CommandStatement> +
             append<&ast::CommandStatement::terms>(ref<AddTerm>) +
             many(append<&ast::CommandStatement::terms>(ref<AddTail>))> {};

  struct ValueList
      : rule<create<ast::ValueList> +
             some(append<&ast::ValueList::items>(ref<CommandStatement>),
                  lit<",">)> {};

  struct DetachedRuleset
      : rule<assign<&ast::DetachedRuleset::body>(ref<Block>)> {};
  // Preserve the existing CommandStatement argument API, including every
  // ownership edge, while keeping detached values out of ExpressionAlt.
  template <class Atom>
  struct AtomicArgument
      : rule<create<ast::CommandStatement>(
            append<&ast::CommandStatement::terms>(create<ast::AddTerm>(
                assign<&ast::AddTerm::operand>(create<ast::MulExpr>(
                    append<&ast::MulExpr::terms>(create<ast::MulTerm>(
                        append<&ast::MulTerm::items>(ref<Atom>))))))))> {};
  struct ArgumentValue
      : rule<ref<AtomicArgument<DetachedRuleset>> | ref<CommandStatement>> {};
  struct ArgumentValueList
      : rule<create<ast::ValueList> +
             some(append<&ast::ValueList::items>(ref<ArgumentValue>),
                  lit<",">)> {};
  struct SingleArgumentValueList
      : rule<create<ast::ValueList> +
             append<&ast::ValueList::items>(ref<ArgumentValue>)> {};
  struct NamedArgument
      : rule<assign<&ast::NamedArgument::name>(ref<VariableName>) + lit<":"> +
             assign<&ast::NamedArgument::value>(ref<SingleArgumentValueList>)> {
  };
  struct NamedArgumentList
      : rule<assign<&ast::NamedArgument::name>(ref<VariableName>) + lit<":"> +
             assign<&ast::NamedArgument::value>(ref<ArgumentValueList>)> {};
  struct MixinArgument
      : rule<ref<AtomicArgument<NamedArgument>> | ref<ArgumentValue>> {};
  struct NamedArgumentGroup
      : rule<create<ast::ValueList> +
             append<&ast::ValueList::items>(
                 ref<AtomicArgument<NamedArgumentList>>)> {};
  struct MixinArgumentGroup
      : rule<ref<NamedArgumentGroup> | ref<ArgumentValueList>> {};

  struct ConditionStatement
      : rule<assign<&ast::ConditionStatement::left>(ref<CommandStatement>) +
             option(assign<&ast::ConditionStatement::op>(CompareOperator) +
                    assign<&ast::ConditionStatement::right>(
                        ref<CommandStatement>))> {};

  struct Condition
      : rule<option(flag<&ast::Condition::negated>(kw<"not">)) + lit<"("> +
             assign<&ast::Condition::test>(ref<ConditionStatement>) +
             lit<")">> {};

  struct Selector;
  struct SelectorsRule;

  static constexpr auto ElementPrefix =
      option(assign<&ast::Element::prefix>(SelectorPrefixOp) |
             flag<&ast::Element::descendant>(SpaceBefore));

  struct Attrib
      : rule<create<ast::Attrib> + ElementPrefix + lit<"["> +
             assign<&ast::Attrib::name>(ref<ID>) +
             option(
                 assign<&ast::Attrib::relate>(AttribRelateOp) +
                 assign<&ast::Attrib::value>(ref<STRING> | ref<ID>) +
                 option(assign<&ast::Attrib::modifier>(ikw<"i"> | ikw<"s">))) +
             lit<"]">> {};

  static constexpr auto RawQuote =
      (lit<"\""> + many(StringEscape | cr<R"(^"\\)">) + lit<"\"">) |
      (lit<"'"> + many(StringEscape | cr<R"(^'\\)">) + lit<"'">);
  struct MediaGroup : terminal<lit<"("> +
                               many(ref<MediaGroup> | RawQuote | StringEscape |
                                    cr<R"(^()'"\\)">) +
                               lit<")">> {};
  struct PseudoName
      : terminal<!(lit<"not"> + many(ref<WS>) + lit<"(">)+ref<ID>> {};
  struct Pseudo
      : rule<create<ast::Pseudo> + ElementPrefix +
             (flag<&ast::Pseudo::isClass>(lit<"::">) |
              lit<":">)+assign<&ast::Pseudo::name>(ref<PseudoName>) +
             option(
                 flag<&ast::Pseudo::hasArguments>(lit<"(">) +
                 option(assign<&ast::Pseudo::argumentSelectors>(
                            ref<SelectorsRule>) |
                        assign<&ast::Pseudo::argumentValues>(ref<ValueList>)) +
                 lit<")">)> {};
  struct ExtendElement;

  struct Negation
      : rule<create<ast::Negation> + ElementPrefix + lit<":"> + kw<"not"> +
             lit<"("> +
             some(append<&ast::Negation::alternatives>(ref<Selector>),
                  lit<",">) +
             lit<")">> {};

  struct Element
      : rule<ref<Attrib> |
             create<ast::NamedElement>(
                 ElementPrefix + assign<&ast::NamedElement::name>(ref<Name>)) |
             create<ast::IdElement>(ElementPrefix + lit<"#"> +
                                    assign<&ast::IdElement::name>(ref<Name>)) |
             ref<ExtendElement> | ref<Pseudo> | ref<Negation> |
             create<ast::ParentRefElement>(ElementPrefix + lit<"&">) |
             create<ast::WildcardElement>(ElementPrefix + lit<"*">)> {};

  static constexpr auto SelectorPart =
      append<&ast::Selector::elements>(ref<Element>);
  static constexpr auto SelectorBody =
      create<ast::Selector> + some(SelectorPart);
  struct Selector : rule<SelectorBody> {};
  // Native CSS guards belong to a single selector. Keep this separate from
  // the ordinary selector list, so neither a first nor a last guarded item
  // can accidentally admit a comma-separated list.
  struct GuardedSelector : rule<SelectorBody + kw<"when"> +
                                assign<&ast::Selector::guard>(ref<Condition>)> {
  };
  struct GuardedSelectors
      : rule<create<ast::Selectors> +
             append<&ast::Selectors::items>(ref<GuardedSelector>)> {};
  static constexpr auto ExtendOptionEnd =
      option(lit<"!">) + kw<"all"> + (lit<")"> | lit<",">);
  struct ExtendSelector
      : rule<create<ast::Selector> + some(!ExtendOptionEnd + SelectorPart)> {};
  struct ExtendTarget
      : rule<assign<&ast::ExtendTarget::selector>(ref<ExtendSelector>) +
             option(assign<&ast::ExtendTarget::option>(kw<"all"> |
                                                       lit<"!all">))> {};
  struct ExtendElement
      : rule<lit<":extend("> +
             some(append<&ast::ExtendElement::targets>(ref<ExtendTarget>),
                  lit<",">) +
             lit<")">> {};

  struct SelectorsRule
      : rule<create<ast::Selectors> +
             some(append<&ast::Selectors::items>(ref<Selector>), lit<",">)> {};

  struct Statement;
  struct BodyStatement;

  struct Property : rule<assign<&ast::Property::name>(ref<Name>) + lit<":"> +
                         assign<&ast::Property::value>(ref<ValueList>)> {};

  // The general Selector fallback can also read `property:pseudo(...)`.
  // Only a mixin name path followed by '(' admits named args, not a CSS
  // pseudo-selector on a property or class. The existing Selector builds it.
  struct MixinBareHead : terminal<some(cr<"A-Za-z0-9_-">)> {};
  struct MixinClassHead : terminal<lit<"."> + some(cr<"A-Za-z0-9_-">)> {};
  static constexpr auto MixinHeadElement =
      ref<MixinClassHead> | (lit<"#"> + gap::none + ref<MixinBareHead>);
  static constexpr auto MixinCallHead =
      MixinHeadElement + many(option(lit<">">) + MixinHeadElement) + lit<"(">;
  // The argument capture paths are identical in statements and values.
  template <class Argument, class Group>
  static constexpr auto MixinArguments =
      flag<&ast::MixinRef::hasArguments>(lit<"(">) +
      option((append<&ast::MixinRef::argumentGroups>(ref<Group>) +
              some(lit<";"> + option(append<&ast::MixinRef::argumentGroups>(
                                  ref<Group>)))) |
             some(append<&ast::MixinRef::args>(ref<Argument>), lit<",">)) +
      lit<")">;
  template <class Argument, class Group>
  static constexpr auto MixinCallBody =
      assign<&ast::MixinRef::target>(ref<Selector>) +
      MixinArguments<Argument, Group> +
      option(flag<&ast::MixinRef::important>(ref<IMPORTANT>)) +
      (lit<";"> | &lit<"}">);
  struct MixinRef : rule<(&MixinCallHead +
                          MixinCallBody<MixinArgument, MixinArgumentGroup>) |
                         (!MixinCallHead +
                          MixinCallBody<ArgumentValue, ArgumentValueList>)> {};

  // Native mixin paths are only . / # names and optional >, not arbitrary
  // CSS selectors. In particular a lookup bracket is not a selector attribute.
  static constexpr auto MixinNameChar = NameChar | NameEscape;
  // A dot and a digit start a number, except inside a path: `#a.2b[c]`.
  struct MIXIN_FIRST_CLASS_NAME
      : terminal<lit<"."> + !d + some(MixinNameChar)> {};
  struct MIXIN_CLASS_NAME : terminal<lit<"."> + some(MixinNameChar)> {};
  struct MIXIN_BARE_NAME : terminal<some(MixinNameChar)> {};
  struct MixinFirstClassName
      : rule<append<&ast::Name::parts>(ref<MIXIN_FIRST_CLASS_NAME>)> {};
  struct MixinClassName
      : rule<append<&ast::Name::parts>(ref<MIXIN_CLASS_NAME>)> {};
  struct MixinIdName : rule<append<&ast::Name::parts>(ref<MIXIN_BARE_NAME>)> {};
  static constexpr auto MixinPathPrefix = option(
      assign<&ast::Element::prefix>(as<ast::SelectorPrefix::child>(lit<">">)));
  struct MixinFirstElement
      : rule<create<ast::NamedElement>(
                 assign<&ast::NamedElement::name>(ref<MixinFirstClassName>)) |
             create<ast::IdElement>(
                 lit<"#"> + gap::none +
                 assign<&ast::IdElement::name>(ref<MixinIdName>))> {};
  struct MixinNextElement
      : rule<create<ast::NamedElement>(
                 MixinPathPrefix +
                 assign<&ast::NamedElement::name>(ref<MixinClassName>)) |
             create<ast::IdElement>(
                 MixinPathPrefix + lit<"#"> + gap::none +
                 assign<&ast::IdElement::name>(ref<MixinIdName>))> {};
  struct MixinValueTarget
      : rule<create<ast::Selector>(
            append<&ast::Selector::elements>(ref<MixinFirstElement>) +
            many(append<&ast::Selector::elements>(ref<MixinNextElement>)))> {};
  struct ValueMixinCall
      : rule<assign<&ast::MixinRef::target>(ref<MixinValueTarget>) +
             MixinArguments<MixinArgument, MixinArgumentGroup>> {};
  struct BareLookupMixinCall
      : rule<assign<&ast::MixinRef::target>(ref<MixinValueTarget>)> {};

  struct LOOKUP_NAME
      : terminal<(repeat<0, 2>(cr<"@$">) + some(cr<"_a-zA-Z0-9-">)) |
                 repeat<1, 2>(cr<"@$">)> {};
  // A named data rule gives even an absent name its empty text value.
  struct LookupName : rule<option(ref<LOOKUP_NAME>)> {};
  static constexpr auto RuleLookups =
      some(lit<"["> + append<&ast::NamespaceValue::lookups>(ref<LookupName>) +
           lit<"]">);
  struct NamespaceValue
      : rule<create<ast::NamespaceValue>(
                 assign<&ast::NamespaceValue::call>(ref<ValueMixinCall> |
                                                    ref<BareLookupMixinCall>) +
                 RuleLookups) |
             ref<VariableLookup>> {};
  struct VariableLookup
      : rule<assign<&ast::NamespaceValue::variable>(ref<VariableName>) +
             gap::none + RuleLookups> {};

  struct Block
      : rule<create<ast::Block> + lit<"{"> +
             many(append<&ast::Block::items>((ref<Property> + lit<";">) |
                                             ref<BodyStatement> |
                                             ref<MixinRef>)) +
             option(append<&ast::Block::items>(ref<Property>)) + lit<"}">> {};

  struct VariableDecl
      : rule<assign<&ast::VariableDecl::name>(ref<DirectVariableName>) +
             lit<":"> + assign<&ast::VariableDecl::value>(ref<ValueList>)> {};

  static constexpr auto MixinGuard =
      kw<"when"> +
      some(append<&ast::MixinDef::guard>(ref<Condition>), kw<"and"> | lit<",">);

  struct Ruleset : rule<assign<&ast::Ruleset::selectors>(ref<GuardedSelectors> |
                                                         ref<SelectorsRule>) +
                        assign<&ast::Ruleset::body>(ref<Block>)> {};

  // In comma mode a comma ends the parameter. In semicolon mode it can
  // belong to a default value, so the two default-value rules stay distinct.
  struct MixinCommaDefault
      : rule<create<ast::ValueList> +
             append<&ast::ValueList::items>(ref<ArgumentValue>)> {};
  struct MixinSemiParam
      : rule<assign<&ast::VariableDecl::name>(ref<VariableName>) + lit<":"> +
             assign<&ast::VariableDecl::value>(ref<ArgumentValueList>)> {};
  struct MixinCommaParam
      : rule<assign<&ast::VariableDecl::name>(ref<VariableName>) + lit<":"> +
             assign<&ast::VariableDecl::value>(ref<MixinCommaDefault>)> {};

  struct MixinLiteralParam : rule<!lit<"@"> + ref<CommandStatement>> {};
  struct MixinDef
      : rule<assign<&ast::MixinDef::selectors>(ref<SelectorsRule>) + lit<"("> +
             option(some(append<&ast::MixinDef::params>(ref<MixinSemiParam> |
                                                        ref<VariableName> |
                                                        ref<MixinLiteralParam>),
                         lit<";">) |
                    some(append<&ast::MixinDef::params>(ref<MixinCommaParam> |
                                                        ref<VariableName> |
                                                        ref<MixinLiteralParam>),
                         lit<",">)) +
             option(flag<&ast::MixinDef::variadic>(ref<ELLIPSIS>)) + lit<")"> +
             option(MixinGuard) + assign<&ast::MixinDef::body>(ref<Block>)> {};

  struct DetachedRulesetDecl
      : rule<assign<&ast::DetachedRulesetDecl::name>(ref<DirectVariableName>) +
             lit<":"> + assign<&ast::DetachedRulesetDecl::body>(ref<Block>) +
             option(lit<";">)> {};
  struct DetachedCall
      : rule<assign<&ast::DetachedCall::target>(ref<DirectVariableName>) +
             gap::none + lit<"()"> + (lit<";"> | &lit<"}"> | eof)> {};
  struct MixinCallStatement
      : rule<assign<&ast::MixinCallStatement::call>(ref<MixinRef>)> {};
  struct ExtendStatement
      : rule<lit<"&"> +
             assign<&ast::ExtendStatement::extension>(ref<ExtendElement>) +
             lit<";">> {};
  struct MediaQuery : terminal<!s + some(ref<MediaGroup> | RawQuote |
                                         StringEscape | cr<R"(^;(){}'"\\)">)> {
  };

  static constexpr auto ImportUrl =
      assign<&ast::Import::url>(ref<STRING>) |
      (kw<"url"> + lit<"("> + assign<&ast::Import::url>(UrlBody) + lit<")">);

  struct Import
      : rule<lit<"@import"> +
             option(lit<"("> +
                    some(append<&ast::Import::options>(ImportOptionAlt),
                         lit<",">) +
                    lit<")">) +
             ImportUrl +
             option(assign<&ast::Import::mediaQuery>(ref<MediaQuery>)) +
             lit<";">> {};

  static constexpr auto PreludeEscape = lit<"\\"> + any;
  static constexpr auto PreludeQuote =
      (lit<"\""> + many(PreludeEscape | cr<R"(^"\\)">) + lit<"\"">) |
      (lit<"'"> + many(PreludeEscape | cr<R"(^'\\)">) + lit<"'">);
  static constexpr auto PreludeUnit = PreludeQuote | PreludeEscape |
                                      through(lit<"/*">, lit<"*/">) |
                                      cr<R"(^{};'"\\)">;
  // A colon immediately after @name starts a variable declaration. Keep it
  // out of the first prelude unit, even when whitespace precedes it.
  struct AtPrelude : terminal<(PreludeQuote | PreludeEscape |
                               cr<R"(^{};:'"\\ \t\r\n)">)+many(PreludeUnit)> {};
  // The name of an at-rule, without and with a dot. Only the first can name the
  // detached ruleset that `@name();` calls.
  static constexpr auto PlainName =
      option(lit<"-">) + cr<"_a-zA-Z"> + many(cr<"_a-zA-Z0-9-">);
  struct AT_NAME : terminal<PlainName> {};
  struct DOTTED_AT_NAME : terminal<(PlainName | option(lit<"-">)) +
                                   (cr<"."> | cr<"Ā-￾">)+many(identCont)> {};
  struct AtRule
      : rule<lit<"@"> + gap::none +
             ((assign<&ast::AtRule::name>(ref<AT_NAME>) +
               !(gap::none + lit<"()"> + (lit<";"> | &lit<"}"> | eof))) |
              assign<&ast::AtRule::name>(ref<DOTTED_AT_NAME>)) +
             option(assign<&ast::AtRule::prelude>(ref<AtPrelude>)) +
             (assign<&ast::AtRule::body>(ref<Block>) | lit<";">)> {};

  static constexpr auto StatementCore =
      ref<DetachedRulesetDecl> | ref<DetachedCall> | ref<ExtendStatement> |
      ref<Import> | ref<Ruleset> | (ref<VariableDecl> + lit<";">) |
      ref<MixinDef> | ref<AtRule>;
  struct BodyStatement : rule<StatementCore> {};
  struct Statement : rule<ref<MixinCallStatement> | StatementCore> {};

  struct Stylesheet
      : rule<create<ast::Stylesheet> +
             many(append<&ast::Stylesheet::statements>(ref<Statement>))> {};

  using entry = Stylesheet;
  using ignored = WS;
  using hidden = list<SL_COMMENT, ML_COMMENT>;
};

}  // namespace less
