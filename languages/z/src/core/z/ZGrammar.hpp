// The Z notation language (Unicode/`.zed` markup, ISO/IEC 13568). A document
// is prose text interspersed with Z paragraphs, each opened by one of three
// box-drawing characters and closed by a fourth.
#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "z/ast.hpp"

namespace z {

struct Z : cursiv::GrammarSpec {
  // A name's own alphabet: any Unicode letter or digit. The handful of
  // letters and words the standard toolkit binds as fixed operators are
  // spelled `kw<>`, so a name still wins where they are not expected.
  static constexpr auto word_boundary = uc::L | uc::Nd | cr<"_↘↙↗↖!?′">;

  static constexpr auto Line = gap::line | gap::has(lit<"\u2028">);

  struct WS : terminal<some(uc::Zs | cr<R"(\t)">)> {};
  struct NL_TRIVIA : terminal<some(cr<R"(\r\n\u{2028})">)> {};
  // Prose between Z paragraphs: anything but the three openers.
  struct TEXT_TOK : terminal<some(cr<"^─┌╷">)> {};

  struct STROKE : terminal<cr<"!?′"> | (lit<"↘"> + uc::Nd + lit<"↖">)> {};
  struct NUMERAL : terminal<some(uc::Nd)> {};
  // `_` and the arrows glue a further run onto a name (`MAX_NAT`, a
  // subscript `x↘1↖`); a name's strokes are lexically part of it too
  // (`file′` is one token, so a schema hidden by name keeps its prime).
  // `expression STROKE` in a rule body decorates what a name's own
  // trailing run could not reach.
  static constexpr auto NameGlue = cr<"_↘↙↗↖"> + some(uc::L | uc::Nd);
  struct NAME : terminal<((uc::L + many(uc::L | uc::Nd) + many(NameGlue)) |
                          some(NameGlue)) +
                         many(cr<"!?′"> | (lit<"↘"> + uc::Nd + lit<"↖">))> {};

  // The standard toolkit (Annex B), fixed: a closed set of names the
  // language always binds as operators, independent of any document's own
  // operator-template paragraphs. Those declarations do not make new
  // operator names usable outside their defining paragraph.
  static constexpr auto PrefixOp =
      kw<"dom", "ran", "first", "second", "id", "succ", "iter", "min", "max",
         "seq", "iseq", "rev", "head", "last", "tail", "front", "squash",
         "disjoint", "pre"> |
      lit<"ℙ"> | lit<"⋃"> | lit<"⋂"> | lit<"𝔽"> | lit<"⁀/"> | lit<"#"> |
      lit<"-">;
  static constexpr auto PostfixOp = lit<"∼"> | lit<"↗+↙"> | lit<"↗*↙">;

  static constexpr auto ToolkitInner =
      levels(left(lit<"×">),                                        //
             left(lit<"◁"> | lit<"⩤">), left(lit<"▷"> | lit<"⩥">),  //
             left(lit<"⊕">), right(lit<"↿">),                       //
             left(lit<"∩"> | lit<"⨾"> | lit<"∘"> | lit<"*"> | kw<"div", "mod"> |
                  lit<"↾">),                                               //
             left(lit<"+"> | lit<"∪"> | lit<"∖"> | lit<"−"> | lit<"⁀">),   //
             left(lit<"⊖">), left(lit<"..">), left(lit<"↦">),              //
             right(lit<"↔"> | lit<"→"> | lit<"⇸"> | lit<"⤔"> | lit<"↣"> |  //
                   lit<"⤀"> | lit<"↠"> | lit<"⤖"> | lit<"⇻"> | lit<"⤕">),  //
             left(lit<"≠"> | lit<"∉"> | lit<"⊆"> | lit<"⊂"> | lit<"≤"> |   //
                  lit<"<"> | lit<"≥"> | lit<">"> |
                  kw<"partition", "prefix", "suffix", "infix"> | lit<"∈"> |  //
                  lit<"=">),                                                 //
             left(lit<"⨟">), left(lit<"⨠">), left(lit<"⨡">));

  static constexpr auto ToolkitOuter =
      levels(left(lit<"∧">), left(lit<"∨">), right(lit<"⇒">), left(lit<"⇔">),
             left(lit<";">));

  // -- expressions -------------------------------------------------------
  struct Expr;
  struct Theta;

  struct DeclEq : rule<assign<&ast::DeclEq::name>(ref<NAME>) + lit<"=="> +
                       assign<&ast::DeclEq::value>(ref<Expr>)> {};

  // Not a named rule: each alternative must keep its own exact class, so the
  // heterogeneous list below can tell which of the three it just built.
  static constexpr auto DeclItem =
      create<ast::DeclNames>(
          some(append<&ast::DeclNames::names>(ref<NAME>), lit<",">) + lit<":"> +
          assign<&ast::DeclNames::type>(ref<Expr>))  //
      | ref<DeclEq> | ref<Expr>;

  struct SchemaText
      : rule<many(append<&ast::SchemaText::decls>(DeclItem),
                  implied(lit<";">, Line)) +
             option(lit<"|"> + many(append<&ast::SchemaText::where>(ref<Expr>),
                                    implied(lit<";">, Line)))> {};

  struct GenericInstArgs
      : rule<assign<&ast::GenericInstantiation::name>(ref<NAME>) + lit<"["> +
             many(append<&ast::GenericInstantiation::args>(ref<Expr>),
                  lit<",">)> {};

  struct Atom
      : rule<assign<&ast::Number::text>(ref<NUMERAL>)  //
             | create<ast::BoolLit>(flag<&ast::BoolLit::value>(kw<"true">) |
                                    kw<"false">)  //
             | (lit<"{"> +
                many(append<&ast::SetExtension::items>(ref<Expr>), lit<",">) +
                lit<"}">)  //
             |
             (lit<"{"> + assign<&ast::SetComprehension::text>(ref<SchemaText>) +
              option(lit<"⦁"> +
                     assign<&ast::SetComprehension::body>(ref<Expr>)) +
              lit<"}">)  //
             | (lit<"["> +
                assign<&ast::SchemaConstruction::text>(ref<SchemaText>) +
                lit<"]">)  //
             | (lit<"⦉"> +
                many(append<&ast::BindingExtension::items>(ref<DeclEq>),
                     lit<",">) +
                lit<"⦊">)  //
             | (lit<"⟨"> +
                many(append<&ast::SeqExtension::items>(ref<Expr>), lit<",">) +
                lit<"⟩">)  //
             | (lit<"("> + lit<"μ"> +
                assign<&ast::CharacteristicMu::text>(ref<SchemaText>) +
                lit<")">)  //
             |
             (lit<"("> + append<&ast::TupleExtension::items>(ref<Expr>) +
              some(lit<","> + append<&ast::TupleExtension::items>(ref<Expr>)) +
              lit<")">)                           //
             | (lit<"("> + ref<Expr> + lit<")">)  //
             | ref<Theta>                         //
             | (ref<GenericInstArgs> + lit<"]">)  //
             | assign<&ast::NameRef::name>(ref<NAME> | lit<"∅">)> {};

  // A toolkit prefix word (`dom`, `last`, ...) used as a plain name.
  struct PrefixName : rule<assign<&ast::NameRef::name>(PrefixOp)> {};

  struct Rename : rule<assign<&ast::Rename::newName>(ref<NAME>) + lit<"/"> +
                       assign<&ast::Rename::oldName>(ref<NAME>)> {};

  // Decoration (strokes), binding selection, tuple selection, renaming:
  // postfix, and tightest after application.
  static constexpr auto Suffix =
      nest<&ast::Decoration::operand>(
          append<&ast::Decoration::strokes>(ref<STROKE>)) |
      nest<&ast::Selection::operand>(
          lit<"."> + assign<&ast::Selection::field>(ref<NAME>)) |
      nest<&ast::TupleSelection::operand>(
          lit<"."> + assign<&ast::TupleSelection::index>(ref<NUMERAL>)) |
      nest<&ast::Renaming::operand>(
          lit<"["> +
          some(append<&ast::Renaming::renames>(ref<Rename>), lit<",">) +
          lit<"]">);
  struct Decorated : rule<(ref<Atom> | ref<PrefixName>)+many(Suffix)> {};

  // Juxtaposition: function application, left-associative. A line break
  // before the argument closes the chain instead of extending it -- without
  // this, a bare schema reference on its own line reads as applied to the
  // declaration that follows it, and the implied `;` between them never
  // gets a chance: `implied()` only fires where the construct in hand
  // truly cannot take the token, and application always could.
  // A prefix word heads a chain only with a suffix (`dom.f x`): `dom x` is an
  // operator and its operand, read by `PrefixApplied`.
  struct Applied
      : rule<((ref<Atom> + many(Suffix)) | (ref<PrefixName> + some(Suffix))) +
             many(!gap::line + !gap::has(lit<"\u2028">) +
                  nest<&ast::Application::func>(
                      assign<&ast::Application::arg>(ref<Decorated>)))> {};

  // Postfix toolkit operators and relational image.
  struct PostfixApplied
      : rule<(ref<Applied> | ref<PrefixName>)+many(
            nest<&ast::Postfix::operand>(
                assign<&ast::Postfix::op>(PostfixOp))  //
            | nest<&ast::Image::fn>(
                  lit<"⦇"> + assign<&ast::Image::arg>(ref<Expr>) + lit<"⦈">))> {
  };

  // Prefix: every toolkit prefix name and `pre`, one tier (self-recursive,
  // so `dom ran f` chains).
  struct PrefixApplied
      : rule<(assign<&ast::Prefix::op>(PrefixOp) +
              assign<&ast::Prefix::operand>(ref<PrefixApplied>)) |
             ref<PostfixApplied>> {};

  // Schema hiding: postfix bracket, repeatable. Spelled `⧹`, the character
  // Z documents actually carry here.
  struct Hidden
      : rule<ref<PrefixApplied> +
             many(nest<&ast::Hide::operand>(
                 lit<"⧹"> + lit<"("> +
                 some(append<&ast::Hide::names>(ref<NAME>), lit<",">) +
                 lit<")">))> {};

  static constexpr auto KnownInfix =
      lit<"×"> | lit<"◁"> | lit<"⩤"> | lit<"▷"> | lit<"⩥"> | lit<"⊕"> |
      lit<"↿"> | lit<"∩"> | lit<"⨾"> | lit<"∘"> | lit<"*"> | kw<"div", "mod"> |
      lit<"↾"> | lit<"+"> | lit<"∪"> | lit<"∖"> | lit<"−"> | lit<"⁀"> |
      lit<"⊖"> | lit<".."> | lit<"↦"> | lit<"↔"> | lit<"→"> | lit<"⇸"> |
      lit<"⤔"> | lit<"↣"> | lit<"⤀"> | lit<"↠"> | lit<"⤖"> | lit<"⇻"> |
      lit<"⤕"> | lit<"≠"> | lit<"∉"> | lit<"⊆"> | lit<"⊂"> | lit<"≤"> |
      lit<"<"> | lit<"≥"> | lit<">"> |
      kw<"partition", "prefix", "suffix", "infix"> | lit<"∈"> | lit<"="> |
      lit<"⨟"> | lit<"⨠"> | lit<"⨡"> | lit<"∧"> | lit<"∨"> | lit<"⇒"> |
      lit<"⇔"> | lit<";">;
  struct CustomOperator
      : terminal<!KnownInfix + !PrefixOp + !PostfixOp +
                 some(!cr<"─-╿|¬⦁⦉⦊⦇⦈⟨⟩⦅⦆⟪⟫"> + (uc::Sm | uc::So))> {};
  struct KnownStep : rule<assign<&ast::OperatorStep::op>(KnownInfix) +
                          assign<&ast::OperatorStep::operand>(ref<Hidden>)> {};
  struct CustomStep : rule<assign<&ast::OperatorStep::op>(ref<CustomOperator>) +
                           assign<&ast::OperatorStep::operand>(ref<Hidden>)> {};
  struct AnyStep : rule<ref<KnownStep> | ref<CustomStep>> {};
  struct CustomSequence
      : rule<assign<&ast::OperatorSequence::first>(ref<Hidden>) +
             many(append<&ast::OperatorSequence::steps>(ref<KnownStep>)) +
             append<&ast::OperatorSequence::steps>(ref<CustomStep>) +
             many(append<&ast::OperatorSequence::steps>(ref<AnyStep>))> {};

  struct InnerOps : infix<Hidden, ast::Infix, ToolkitInner> {};

  // Negation: looser than every relation and toolkit operator (it negates a
  // whole fact, `¬ x ∈ A` is `¬(x ∈ A)`), tighter than the schema calculus.
  struct Negated : rule<(assign<&ast::Prefix::op>(lit<"¬">) +
                         assign<&ast::Prefix::operand>(ref<Negated>))  //
                        | ref<InnerOps>> {};

  struct OuterOps : infix<Negated, ast::Infix, ToolkitOuter> {};

  struct IfThenElse
      : rule<kw<"if"> + assign<&ast::IfThenElse::cond>(ref<Expr>) + kw<"then"> +
             assign<&ast::IfThenElse::thenValue>(ref<Expr>) + kw<"else"> +
             assign<&ast::IfThenElse::elseValue>(ref<Expr>)> {};

  struct Let : rule<kw<"let"> +
                    some(append<&ast::Let::bindings>(ref<DeclEq>), lit<";">) +
                    lit<"⦁"> + assign<&ast::Let::body>(ref<Expr>)> {};

  struct Theta
      : rule<lit<"θ"> +
             assign<&ast::BindingConstructionTheta::operand>(ref<Decorated>) +
             many(append<&ast::BindingConstructionTheta::strokes>(
                 ref<STROKE>))> {};

  struct Quantifier
      : rule<(assign<&ast::Quantifier::kind>(lit<"∀">) +
              assign<&ast::Quantifier::text>(ref<SchemaText>) + lit<"⦁"> +
              assign<&ast::Quantifier::body>(ref<Expr>))  //
             | (assign<&ast::Quantifier::kind>(lit<"∃">) +
                option(flag<&ast::Quantifier::uniqueExists>(lit<"↘1↖">)) +
                assign<&ast::Quantifier::text>(ref<SchemaText>) + lit<"⦁"> +
                assign<&ast::Quantifier::body>(ref<Expr>))  //
             | (assign<&ast::Quantifier::kind>(lit<"λ">) +
                assign<&ast::Quantifier::text>(ref<SchemaText>) + lit<"⦁"> +
                assign<&ast::Quantifier::body>(ref<Expr>))  //
             | (assign<&ast::Quantifier::kind>(lit<"μ">) +
                assign<&ast::Quantifier::text>(ref<SchemaText>) + lit<"⦁"> +
                assign<&ast::Quantifier::body>(ref<Expr>))> {};

  struct Expr : rule<ref<CustomSequence> | ref<Quantifier>  //
                     | ref<Let>                             //
                     | ref<IfThenElse>                      //
                     | ref<OuterOps>> {};

  // -- paragraphs & sections ---------------------------------------------

  struct OperatorTemplateBody : terminal<some(cr<"^)">)> {};

  struct OperatorTemplate
      : rule<(assign<&ast::OperatorTemplate::category>(kw<"relation">) |
              (assign<&ast::OperatorTemplate::category>(
                   kw<"function", "generic">) +
               option(
                   flag<&ast::OperatorTemplate::hasPrec>(
                       assign<&ast::OperatorTemplate::precedence>(
                           ref<NUMERAL>)) +
                   (flag<&ast::OperatorTemplate::rightAssoc>(kw<"rightassoc">) |
                    kw<"leftassoc">)))) +
             lit<"("> +
             option(assign<&ast::OperatorTemplate::text>(
                 ref<OperatorTemplateBody>)) +
             lit<")">> {};

  struct FreeTypeBranch
      : rule<assign<&ast::FreeTypeBranch::name>(ref<NAME>) +
             option(lit<"⟪"> +
                    assign<&ast::FreeTypeBranch::payload>(ref<Expr>) +
                    lit<"⟫">)> {};

  struct FreeType
      : rule<assign<&ast::FreeType::name>(ref<NAME>) + lit<"::="> +
             some(append<&ast::FreeType::branches>(ref<FreeTypeBranch>),
                  lit<"|">)> {};

  struct PlainParagraph
      : rule<(lit<"["> +
              some(append<&ast::GivenTypes::names>(ref<NAME>), lit<",">) +
              lit<"]">) |
             ref<OperatorTemplate> |
             (assign<&ast::HorizontalDef::name>(ref<NAME>) +
              option(lit<"["> +
                     some(append<&ast::HorizontalDef::formals>(ref<NAME>),
                          lit<",">) +
                     lit<"]">) +
              lit<"=="> + assign<&ast::HorizontalDef::value>(ref<Expr>)) |
             some(append<&ast::FreeTypes::types>(ref<FreeType>), lit<"&">) |
             (option(
                  lit<"["> +
                  some(append<&ast::Conjecture::formals>(ref<NAME>), lit<",">) +
                  lit<"]">) +
              lit<"⊢?"> + assign<&ast::Conjecture::value>(ref<Expr>))> {};

  struct BoxedParagraph
      : rule<
            (create<ast::SchemaDef>(
                 flag<&ast::SchemaDef::isAxiomatic>(lit<"╷">) +
                 option(lit<"═"> + lit<"["> +
                        some(append<&ast::SchemaDef::formals>(ref<NAME>),
                             lit<",">) +
                        lit<"]">) +
                 assign<&ast::SchemaDef::text>(ref<SchemaText>)) |
             create<ast::SchemaDef>(
                 lit<"┌"> +
                 ((lit<"═"> + assign<&ast::SchemaDef::name>(ref<NAME>) +
                   lit<"["> +
                   some(append<&ast::SchemaDef::formals>(ref<NAME>), lit<",">) +
                   lit<"]">) |
                  assign<&ast::SchemaDef::name>(ref<NAME>)) +
                 assign<&ast::SchemaDef::text>(ref<SchemaText>))) +
            lit<"└">> {};

  // An unboxed ZED environment can contain several newline-separated
  // paragraphs. Append directly to the owning specification/section.
  template <auto Member>
  static constexpr auto ParagraphItems =
      (lit<"─"> + some(append<Member>(ref<PlainParagraph>), Line) + lit<"└">) |
      append<Member>(ref<BoxedParagraph>);

  static constexpr auto SectionHeader =
      lit<"─"> + kw<"section"> + assign<&ast::Section::name>(ref<NAME>) +
      option(kw<"parents"> +
             some(append<&ast::Section::parents>(ref<NAME>), lit<",">)) +
      lit<"└">;

  // Prose commonly separates a section's paragraphs; without this, a
  // paragraph after a comment would read as a fresh top-level item instead
  // of the section's own.
  struct Section
      : rule<SectionHeader +
             many(ref<TEXT_TOK> | ParagraphItems<&ast::Section::body>)> {};

  // A section keeps all that follows it up to the next section, so only a
  // section can follow one: its end is never a second reading of its text.
  struct Specification
      : rule<many(ref<TEXT_TOK> | ParagraphItems<&ast::Specification::items>) +
             many(append<&ast::Specification::items>(ref<Section>))> {};

  using entry = Specification;
  using ignored = list<WS, NL_TRIVIA>;
};

}  // namespace z
