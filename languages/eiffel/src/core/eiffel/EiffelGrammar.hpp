// The eiffel language: its grammar.
#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "eiffel/ast.hpp"

namespace eiffel {

struct Eiffel : cursiv::GrammarSpec {
  static constexpr auto word_boundary = cr<"a-zA-Z0-9_À-ÿ">;

  struct WS : terminal<some(cr<R"( \t\n\r﻿)">)> {};
  struct COMMENT : terminal<lit<"--"> + many(cr<R"(^\n)">)> {};

  static constexpr auto ReservedWord =
      ikw<"across", "agent", "alias", "all", "and", "as", "assign", "attached",
          "attribute", "check", "class", "convert", "create", "current",
          "debug", "deferred", "detachable", "do", "else", "elseif", "end",
          "ensure", "expanded", "export", "external", "false", "feature",
          "from", "frozen", "if", "implies", "inherit", "inspect", "invariant",
          "is", "like", "local", "loop", "not", "note", "obsolete", "old",
          "once", "or", "precursor", "pure", "redefine", "reference", "rename",
          "require", "rescue", "result", "retry", "select", "separate", "then",
          "true", "undefine", "unique", "until", "variant", "void", "when",
          "xor">;
  struct ID : terminal<!ReservedWord + cr<"a-zA-ZÀ-ÿ"> + many(word_boundary)> {
  };
  // "tuple" is a soft keyword: spelled once so it stays usable as a name
  // everywhere else (docs/reference/grammar.md, soft keywords).
  struct NAME : rule<ref<ID> | ikw<"tuple">> {};

  template <auto Digit>
  static constexpr auto Digits = Digit + many(Digit | (some(lit<"_">) + Digit));
  static constexpr auto DecimalDigits = Digits<d>;
  static constexpr auto INT_BODY =
      (lit<"0"> + cr<"bB"> + Digits<cr<"01">>) |
      (lit<"0"> + cr<"cC"> + Digits<cr<"0-7">>) |
      (lit<"0"> + cr<"xX"> + Digits<cr<"0-9a-fA-F">>) | DecimalDigits;
  static constexpr auto NewLine = lit<"\r\n"> | cr<R"(\r\n)">;
  static constexpr auto BlankOrTab = cr<R"( \t)">;
  // One shared character-code syntax, also valid inside basic strings.
  static constexpr auto PercentCharacter =
      lit<"%"> +
      (cr<R"(ABCDFHLNQRSTUV%'"()<>)"> | (lit<"/"> + INT_BODY + lit<"/">));
  static constexpr auto STR_ESCAPE =
      PercentCharacter |
      (lit<"%"> + many(BlankOrTab) + NewLine + many(BlankOrTab) + lit<"%">);
  struct BASIC_STRING
      : terminal<lit<"\""> + many(STR_ESCAPE | cr<R"(^%"\x00-\x1f\x7f)">) +
                 lit<"\"">> {};
  struct VerbatimTag {};
  // Delimiter labels must match exactly (ECMA-367 8.29.15). Literal text
  // remains raw; `same` also prevents an unrelated ]" ending the token.
  static constexpr auto VerbatimLabel = cr<R"(^"\x00-\x20\x7f)">;
  static constexpr auto VerbatimLine = many(BlankOrTab) + NewLine;
  template <auto Bracket>
  static constexpr auto VerbatimClose =
      many(BlankOrTab) + Bracket + same<VerbatimTag> + lit<"\"">;
  template <auto Open, auto Close>
  static constexpr auto VerbatimBody =
      lit<"\""> + mark<VerbatimTag>(many(VerbatimLabel)) + Open + VerbatimLine +
      many(!VerbatimClose<Close> + many(cr<R"(^\r\n)">) + NewLine) +
      VerbatimClose<Close>;
  struct VERBATIM_STRING : terminal<VerbatimBody<lit<"[">, lit<"]">> |
                                    VerbatimBody<lit<"{">, lit<"}">>> {};

  struct CHAR_CONST
      : terminal<lit<"'"> +
                 (PercentCharacter | cr<R"(^%'\x00-\x1f\x7f)">)+lit<"'">> {};

  struct INTEGER : terminal<INT_BODY + !word_boundary> {};
  struct REAL : terminal<((DecimalDigits + lit<".", !lit<".">> +
                           option(DecimalDigits)) |
                          (lit<"."> + DecimalDigits)) +
                         option(cr<"eE"> + option(cr<"+-">) + DecimalDigits) +
                         !word_boundary> {};

  // Admits {":=.", ":=+", ":=-", "<<-", "<<+", "<<>", "<<>>"} as free
  // operators too (over-acceptance of a handful of unusual spellings, not
  // exercised by any corpus file).
  // Never spelled as a standard operator: those are literals of their own.
  static constexpr auto FREE_CH =
      cr<R"(-!#$%&*+\\/:.<=>?@^|~--¡-¬°-¶)"
         "¹-¿×÷∀-⋿⨀-⫿⟀-⟯⦀-⧿⌀-⏿"
         "■-◿←-⇿⟰-⟿⤀-⥿⬀-⯿">;
  struct FREE_OP
      : terminal<
            !(lit<"?="> + !FREE_CH) +
            (cr<R"(#%&\\@|--¡-¥§-«°-¶¹-¿×÷)"
               "∁-∂∄-⋿⨀-⫿⟀-⟯⦀-⧿⌀-⏿■-"
               "◿←-⇿⟰-⟱⟴-⟿⤀-⥿⬀-⯿"> |
            (cr<"!#$%&*+=?@^|~--¡-¬°-¶¹-¿×"
                "÷∀-⋿⨀-⫿⟀-⟯⦀-⧿⌀-⏿■-◿"
                "←-⇿⟰-⟿⤀-⥿⬀-⯿"> +
             FREE_CH) |
            (lit<"-"> + cr<R"(-!#$%&*+\\/:.<=?@^|~--¡-¬°-¶)"
                           "¹-¿×÷∀-⋿⨀-⫿⟀-⟯⦀-⧿⌀-⏿"
                           "■-◿←-⇿⟰-⟿⤀-⥿⬀-⯿">) |
            (lit<"."> + cr<R"(-!#$%&*+\\/:<=>?@^|~--¡-¬°-¶)"
                           "¹-¿×÷∀-⋿⨀-⫿⟀-⟯⦀-⧿⌀-⏿"
                           "■-◿←-⇿⟰-⟿⤀-⥿⬀-⯿">) |
            (lit<"/"> + cr<R"(-!#$%&*+\\:.<>?@^|--¡-¬°-¶¹-)"
                            "¿×÷∀-⋿⨀-⫿⟀-⟯⦀-⧿⌀-⏿■-"
                            "◿←-⇿⟰-⟿⤀-⥿⬀-⯿">) |
             (lit<":"> + cr<R"(-!#$%&*+\\/:.<>?@^|~--¡-¬°-¶)"
                            "¹-¿×÷∀-⋿⨀-⫿⟀-⟯⦀-⧿⌀-⏿"
                            "■-◿←-⇿⟰-⟿⤀-⥿⬀-⯿">) |
             (lit<"<"> + cr<R"(-!#$%&*+\\/:.>?@^|~--¡-¬°-¶¹-)"
                            "¿×÷∀-⋿⨀-⫿⟀-⟯⦀-⧿⌀-⏿■-"
                            "◿←-⇿⟰-⟿⤀-⥿⬀-⯿">) |
             (lit<">"> + cr<R"(-!#$%&*+\\/:.<?@^|~--¡-¬°-¶¹-)"
                            "¿×÷∀-⋿⨀-⫿⟀-⟯⦀-⧿⌀-⏿■-"
                            "◿←-⇿⟰-⟿⤀-⥿⬀-⯿">) |
             (lit<"\\"> + cr<"-!#$%&*+/:.<=>?@^|~--¡-¬°-¶¹-"
                             "¿×÷∀-⋿⨀-⫿⟀-⟯⦀-⧿⌀-⏿■-"
                             "◿←-⇿⟰-⟿⤀-⥿⬀-⯿">) |
             (FREE_CH + FREE_CH + some(FREE_CH)))> {};

  // ---- Types ----

  struct Expression;
  struct Type;
  struct Instruction;

  struct EntityDeclGroup
      : rule<some(append<&ast::EntityDeclGroup::names>(ref<NAME>), lit<",">) +
             lit<":"> + assign<&ast::EntityDeclGroup::type>(ref<Type>)> {};

  struct Type
      : rule<many(append<&ast::Type::modifiers>(
                 ikw<"attached", "detachable", "separate", "expanded">)) +
             (create<ast::TupleType>(
                  ikw<"tuple"> + lit<"["> +
                  many(append<&ast::TupleType::params>(ref<EntityDeclGroup>),
                       many(lit<";">)) +
                  lit<"]">)  //
              | create<ast::AnchoredType>(
                    option(assign<&ast::AnchoredType::attachment>(lit<"?"> |
                                                                  lit<"!">)) +
                    ikw<"like"> +
                    assign<&ast::AnchoredType::anchor>(ref<Expression>))  //
              | create<ast::ClassType>(
                    option(assign<&ast::ClassType::attachment>(lit<"?"> |
                                                               lit<"!">)) +
                    assign<&ast::ClassType::name>(ref<NAME>) +
                    option(lit<"["> +
                           some(append<&ast::ClassType::generics>(ref<Type>),
                                lit<",">) +
                           lit<"]">)))> {};

  struct ManifestValue : rule<ikw<"true", "false"> | ref<CHAR_CONST> |
                              (option(lit<"+"> | lit<"-">) + ref<REAL>) |
                              (option(lit<"+"> | lit<"-">) + ref<INTEGER>) |
                              ref<BASIC_STRING> | ref<VERBATIM_STRING>> {};

  struct ManifestString : rule<ref<BASIC_STRING> | ref<VERBATIM_STRING>> {};

  struct ManifestConstant
      : rule<option(lit<"{"> + assign<&ast::ManifestConstant::type>(ref<Type>) +
                    lit<"}">) +
             assign<&ast::ManifestConstant::text>(ref<ManifestValue>)> {};

  struct ManifestTypeOnly
      : rule<lit<"{"> + assign<&ast::ManifestConstant::type>(ref<Type>) +
             lit<"}">> {};

  // ---- Expressions ----

  struct Variable;
  struct RoutineBody;
  struct QualifiedCall;
  struct Index;

  // The arguments of a call: a `(` after a name always opens them, even on the
  // next line.
  template <auto Called, auto Args, class Actual = Expression>
  static constexpr auto Arguments =
      option(commit(flag<Called>(lit<"(">),
                    many(append<Args>(ref<Actual>), lit<",">) + lit<")">));

  struct NonObjectCall
      : rule<lit<"{"> + assign<&ast::NonObjectCallExpr::type>(ref<Type>) +
             lit<"}"> + lit<"."> +
             assign<&ast::NonObjectCallExpr::member>(ref<NAME>) +
             Arguments<&ast::NonObjectCallExpr::called,
                       &ast::NonObjectCallExpr::args>> {};

  struct Precursor
      : rule<ikw<"precursor"> +
             option(lit<"{"> + assign<&ast::Precursor::parentClass>(ref<NAME>) +
                    lit<"}">) +
             Arguments<&ast::Precursor::called, &ast::Precursor::args>> {};

  struct AgentActual
      : rule<assign<&ast::AgentActual::value>(ref<Expression>)  //
             | (option(lit<"{"> +
                       assign<&ast::AgentActual::placeholderType>(ref<Type>) +
                       lit<"}">) +
                flag<&ast::AgentActual::placeholder>(lit<"?">))> {};

  // An expression in parentheses.
  struct Paren
      : rule<lit<"("> + assign<&ast::ParenExpr::inner>(ref<Expression>) +
             lit<")">> {};

  // What a `$` applies to, or the target of an agent: a name, `Current`,
  // `Result` or an expression in parentheses.
  struct Target : rule<ref<Variable> |
                       create<ast::CurrentExpr>(ikw<"current">) | ref<Paren>> {
  };

  // A named agent, whose target can also be a type as in `agent {A}.f`, or an
  // inline one.
  struct Agent
      : rule<ikw<"agent"> +
             ((option(assign<&ast::Agent::target>(ref<Target> |
                                                  ref<ManifestTypeOnly>) +
                      lit<".">) +
               assign<&ast::Agent::member>(ref<NAME>)) |
              (option(
                   lit<"("> +
                   many(append<&ast::Agent::inlineParams>(ref<EntityDeclGroup>),
                        many(lit<";">)) +
                   lit<")">) +
               option(lit<":"> + assign<&ast::Agent::inlineType>(ref<Type>)) +
               assign<&ast::Agent::inlineBody>(ref<RoutineBody>))) +
             Arguments<&ast::Agent::called, &ast::Agent::args, AgentActual>> {};

  struct ObjectTest
      : rule<lit<"{"> + assign<&ast::ObjectTest::name>(ref<NAME>) + lit<":"> +
             assign<&ast::ObjectTest::type>(ref<Type>) + lit<"}"> +
             assign<&ast::ObjectTest::value>(ref<Expression>)> {};

  struct CondBranch
      : rule<assign<&ast::CondBranch::cond>(ref<Expression>) + ikw<"then"> +
             assign<&ast::CondBranch::value>(ref<Expression>)> {};

  struct Call : rule<assign<&ast::NameExpr::name>(ref<NAME>) +
                     Arguments<&ast::NameExpr::called, &ast::NameExpr::args>> {
  };

  struct Atom
      : rule<ref<Paren>  //
             | (lit<"(|"> +
                assign<&ast::ParenTargetExpr::inner>(ref<Expression>) +
                lit<"|)">)                               //
             | create<ast::CurrentExpr>(ikw<"current">)  //
             | create<ast::ResultExpr>(ikw<"result">)    //
             | create<ast::VoidExpr>(ikw<"void">)        //
             | (ikw<"across"> +
                assign<&ast::AcrossExpr::source>(ref<Expression>) + ikw<"as"> +
                assign<&ast::AcrossExpr::varName>(ref<NAME>) +
                (flag<&ast::AcrossExpr::isAll>(ikw<"all">) |
                 ikw<"some">)+assign<&ast::AcrossExpr::body>(ref<Expression>) +
                ikw<"end">)                                        //
             | assign<&ast::PrecursorExpr::value>(ref<Precursor>)  //
             | (ikw<"create"> + lit<"{"> +
                assign<&ast::CreationExpr::type>(ref<Type>) + lit<"}"> +
                option(commit(lit<".">,
                              assign<&ast::CreationExpr::member>(ref<NAME>) +
                                  Arguments<&ast::CreationExpr::called,
                                            &ast::CreationExpr::args>)))  //
             | (ikw<"if"> +
                some(append<&ast::ConditionalExpr::branches>(ref<CondBranch>),
                     ikw<"elseif">) +
                ikw<"else"> +
                assign<&ast::ConditionalExpr::elseValue>(ref<Expression>) +
                ikw<"end">)           //
             | ref<NonObjectCall>     //
             | ref<ManifestConstant>  //
             | (option(lit<"{"> + assign<&ast::ManifestArray::type>(ref<Type>) +
                       lit<"}">) +
                lit<"<<"> +
                many(append<&ast::ManifestArray::items>(ref<Expression>),
                     lit<",">) +
                lit<">>">)  //
             | (lit<"["> +
                many(append<&ast::ManifestTuple::items>(ref<Expression>),
                     lit<",">) +
                lit<"]">)  //
             | (ikw<"once"> +
                assign<&ast::OnceStringExpr::text>(ref<ManifestString>))  //
             | ref<Call>> {};

  struct Postfix : rule<ref<Atom> | ref<QualifiedCall> | ref<Index>> {};
  struct QualifiedCall
      : rule<
            assign<&ast::QualifiedCall::target>(ref<Postfix>) + lit<"."> +
            assign<&ast::QualifiedCall::member>(ref<NAME>) +
            Arguments<&ast::QualifiedCall::called, &ast::QualifiedCall::args>> {
  };
  struct Index
      : rule<assign<&ast::IndexExpr::target>(ref<Postfix>) + lit<"["> +
             many(append<&ast::IndexExpr::indices>(ref<Expression>), lit<",">) +
             lit<"]">> {};

  struct Address
      : rule<lit<"$"> + assign<&ast::AddressExpr::operand>(ref<Target>)> {};

  // These end with an expression, which takes any `.` or `[` that follows.
  struct Enclosing
      : rule<ref<ObjectTest>  //
             |
             (assign<&ast::QuantifierExpr::kind>(lit<"∀">) +
              assign<&ast::QuantifierExpr::name>(ref<NAME>) + lit<":"> +
              assign<&ast::QuantifierExpr::domain>(ref<Expression>) + lit<"¦"> +
              assign<&ast::QuantifierExpr::body>(ref<Expression>))  //
             |
             (assign<&ast::QuantifierExpr::kind>(lit<"∃">) +
              assign<&ast::QuantifierExpr::name>(ref<NAME>) + lit<":"> +
              assign<&ast::QuantifierExpr::domain>(ref<Expression>) + lit<"¦"> +
              assign<&ast::QuantifierExpr::body>(ref<Expression>))  //
             | (ikw<"attached"> +
                option(lit<"{"> + assign<&ast::AttachedExpr::type>(ref<Type>) +
                       lit<"}">) +
                assign<&ast::AttachedExpr::value>(ref<Expression>) +
                option(ikw<"as"> +
                       assign<&ast::AttachedExpr::asName>(ref<NAME>)))  //
             | (ikw<"once"> +
                option(lit<"{"> + assign<&ast::OnceExpr::type>(ref<Type>) +
                       lit<"}">) +
                assign<&ast::OnceExpr::value>(ref<Expression>))> {};

  // A `.` or a `[` after a postfix expression always goes on with it, even on
  // the next line.
  struct Operand
      : rule<ref<Enclosing> | (ref<Postfix> + !(lit<"."> | lit<"[">)) |
             ref<Address> | ref<Agent>> {};

  struct AndThenOp : rule<ikw<"and"> + ikw<"then">> {};
  struct OrElseOp : rule<ikw<"or"> + ikw<"else">> {};

  // Prefix operators, free operators, `^`, multiplicative and additive, the
  // tightest first.
  struct AddSubLevel
      : infix<Operand, ast::BinaryExpr,
              levels(prefix<ast::UnaryExpr>(ikw<"old", "not"> | lit<"¬"> |
                                            lit<"+"> | lit<"-"> |
                                            ref<FREE_OP>),                 //
                     left(ref<FREE_OP>),                                   //
                     right(lit<"^">),                                      //
                     left(lit<"*"> | lit<"/"> | lit<"//"> | lit<"\\\\">),  //
                     left(lit<"+"> | lit<"-">))> {};

  // A `+`, a `-` or a free operator after an operand always is binary.
  struct IntervalLevel
      : rule<(create<ast::IntervalExpr>(
                  assign<&ast::IntervalExpr::first>(ref<AddSubLevel>) +
                  lit<".."> +
                  assign<&ast::IntervalExpr::last>(ref<AddSubLevel>))  //
              | ref<AddSubLevel>)+!(lit<"+"> | lit<"-"> | ref<FREE_OP>)> {};

  // Comparisons, then `and`, `or` and `implies`, the tightest first.
  struct Expression
      : infix<IntervalLevel, ast::BinaryExpr,
              levels(left(lit<"="> | lit<"/="> | lit<"~"> | lit<"/~"> |
                          lit<"<="> | lit<">="> | lit<"<"> | lit<">">),
                     left(ikw<"and"> | ref<AndThenOp>),
                     left(ikw<"or"> | ref<OrElseOp> | ikw<"xor">),
                     left(ikw<"implies">))> {};

  // ---- Instructions ----

  struct Compound : rule<many(lit<";">) +
                         many(append<&ast::Compound::items>(ref<Instruction>) +
                              many(lit<";">))> {};

  static constexpr auto AssertionBody =
      assign<&ast::AssertionClause::condition>(ref<Expression>) |
      flag<&ast::AssertionClause::isClassMark>(ikw<"class">);
  // The first tokens of a condition: a tag before one is not alone. `once` can
  // also open the body that follows the assertion.
  static constexpr auto ConditionStart =
      ref<ID> |
      ikw<"tuple", "across", "agent", "attached", "create", "current", "false",
          "if", "not", "old", "precursor", "result", "true", "void"> |
      ref<INTEGER> | ref<REAL> | ref<CHAR_CONST> | ref<BASIC_STRING> |
      ref<VERBATIM_STRING> | ref<FREE_OP> | lit<"+"> | lit<"-"> | lit<"¬"> |
      lit<"$"> | lit<"("> | lit<"(|"> | lit<"["> | lit<"{"> | lit<"<<"> |
      lit<"∀"> | lit<"∃">;
  struct AssertionClause
      : rule<AssertionBody | (assign<&ast::AssertionClause::tag>(ref<NAME>) +
                              lit<":"> + (AssertionBody | !ConditionStart))> {};

  struct Assertion
      : rule<many(lit<";">) +
             many(append<&ast::Assertion::clauses>(ref<AssertionClause>) +
                  many(lit<";">))> {};

  struct Variable : rule<create<ast::ResultExpr>(ikw<"result">) |
                         assign<&ast::NameExpr::name>(ref<NAME>)> {};

  // An instruction can also call a feature of the cursor of an iteration, as
  // in `@item.forth`.
  struct CursorMark : rule<&lit<"@"> + ref<FREE_OP> + &ref<ID>> {};
  template <auto Target>
  static constexpr auto OrCursor =
      Target |
      create<ast::UnaryExpr>(assign<&ast::UnaryExpr::op>(ref<CursorMark>) +
                             assign<&ast::UnaryExpr::operand>(Target));

  // Only a variable can take the `?=` of an assignment attempt.
  struct Assignment
      : rule<((assign<&ast::Assignment::target>(ref<Variable>) +
               (lit<":="> | flag<&ast::Assignment::attempt>(lit<"?=">))) |
              (assign<&ast::Assignment::target>(
                   ref<NonObjectCall> |
                   OrCursor<ref<QualifiedCall> | ref<Index>>) +
               lit<":=">)) +
             assign<&ast::Assignment::value>(ref<Expression>)> {};

  struct CreationInstruction
      : rule<ikw<"create"> +
             option(lit<"<"> +
                    assign<&ast::CreationInstruction::passiveRegionClass>(
                        ref<NAME>) +
                    lit<">">) +
             option(lit<"{"> +
                    assign<&ast::CreationInstruction::type>(ref<Type>) +
                    lit<"}">) +
             assign<&ast::CreationInstruction::target>(ref<Variable>) +
             option(lit<"."> +
                    assign<&ast::CreationInstruction::member>(ref<NAME>) +
                    Arguments<&ast::CreationInstruction::called,
                              &ast::CreationInstruction::args>)> {};

  struct IfBranch
      : rule<assign<&ast::IfBranch::cond>(ref<Expression>) + ikw<"then"> +
             assign<&ast::IfBranch::body>(ref<Compound>)> {};

  struct Conditional
      : rule<ikw<"if"> +
             some(append<&ast::IfInstruction::branches>(ref<IfBranch>),
                  ikw<"elseif">) +
             option(ikw<"else"> +
                    assign<&ast::IfInstruction::elseBody>(ref<Compound>)) +
             ikw<"end">> {};

  struct ChoiceAtom
      : rule<ref<ManifestConstant> | ref<ManifestTypeOnly> |
             ref<NonObjectCall> | assign<&ast::NameExpr::name>(ref<NAME>)> {};

  struct Choice
      : rule<assign<&ast::Choice::low>(ref<ChoiceAtom>) +
             option(lit<".."> + assign<&ast::Choice::high>(ref<ChoiceAtom>))> {
  };

  struct WhenBranch
      : rule<ikw<"when"> +
             some(append<&ast::WhenBranch::choices>(ref<Choice>), lit<",">) +
             ikw<"then"> + assign<&ast::WhenBranch::body>(ref<Compound>)> {};

  struct MultiBranch
      : rule<ikw<"inspect"> +
             assign<&ast::InspectInstruction::subject>(ref<Expression>) +
             many(append<&ast::InspectInstruction::branches>(ref<WhenBranch>)) +
             option(ikw<"else"> +
                    assign<&ast::InspectInstruction::elseBody>(ref<Compound>)) +
             ikw<"end">> {};

  // A loop opens with `from` or `across`.
  struct Loop
      : rule<&ikw<"across", "from"> +
             option(
                 ikw<"across"> +
                 assign<&ast::LoopInstruction::acrossSource>(ref<Expression>) +
                 ikw<"as"> +
                 assign<&ast::LoopInstruction::acrossVar>(ref<NAME>)) +
             option(ikw<"from"> +
                    assign<&ast::LoopInstruction::initBody>(ref<Compound>)) +
             option(ikw<"invariant"> +
                    assign<&ast::LoopInstruction::invariant>(ref<Assertion>)) +
             option(ikw<"variant"> +
                    option(assign<&ast::LoopInstruction::variantBeforeTag>(
                               ref<NAME>) +
                           lit<":">) +
                    assign<&ast::LoopInstruction::variantBefore>(
                        ref<Expression>)) +
             option(ikw<"until"> +
                    assign<&ast::LoopInstruction::untilCond>(ref<Expression>)) +
             ((ikw<"loop"> +
               assign<&ast::LoopInstruction::loopBody>(ref<Compound>))  //
              | (ikw<"all"> +
                 assign<&ast::LoopInstruction::allCond>(ref<Expression>))  //
              | (ikw<"some"> +
                 assign<&ast::LoopInstruction::someCond>(ref<Expression>))) +
             option(
                 ikw<"variant"> +
                 option(
                     assign<&ast::LoopInstruction::variantAfterTag>(ref<NAME>) +
                     lit<":">) +
                 assign<&ast::LoopInstruction::variantAfter>(ref<Expression>)) +
             ikw<"end">> {};

  struct Debug
      : rule<ikw<"debug"> +
             option(
                 lit<"("> +
                 some(append<&ast::DebugInstruction::keys>(ref<ManifestString>),
                      lit<",">) +
                 lit<")">) +
             assign<&ast::DebugInstruction::body>(ref<Compound>) + ikw<"end">> {
  };

  struct NotesRule;

  struct Check
      : rule<ikw<"check"> +
             assign<&ast::CheckInstruction::assertion>(ref<Assertion>) +
             option(assign<&ast::CheckInstruction::notes>(ref<NotesRule>)) +
             ikw<"end">> {};

  struct ConditionalCheck
      : rule<ikw<"check"> +
             assign<&ast::ConditionalCheckInstruction::assertion>(
                 ref<Assertion>) +
             ikw<"then"> +
             assign<&ast::ConditionalCheckInstruction::body>(ref<Compound>) +
             ikw<"end">> {};

  struct Retry : rule<create<ast::RetryInstruction>(ikw<"retry">)> {};

  struct InlineSeparateArg
      : rule<assign<&ast::InlineSeparateArg::value>(ref<Expression>) +
             ikw<"as"> + assign<&ast::InlineSeparateArg::name>(ref<NAME>)> {};

  struct InlineSeparate
      : rule<ikw<"separate"> +
             some(append<&ast::InlineSeparateInstruction::args>(
                      ref<InlineSeparateArg>),
                  lit<",">) +
             ikw<"do"> +
             assign<&ast::InlineSeparateInstruction::body>(ref<Compound>) +
             ikw<"end">> {};

  struct Iterator
      : rule<lit<"⟳"> + assign<&ast::IteratorInstruction::name>(ref<NAME>) +
             lit<":"> +
             assign<&ast::IteratorInstruction::source>(ref<Expression>) +
             lit<"¦"> + assign<&ast::IteratorInstruction::body>(ref<Compound>) +
             lit<"⟲">> {};

  // An instruction is a call or an assignment, not any expression. It starts
  // with no sign, `[` or `once`; an `if` or an `across` opens an instruction of
  // its own.
  struct Instruction
      : rule<ref<CreationInstruction>        //
             | ref<Conditional>              //
             | ref<MultiBranch>              //
             | ref<Loop>                     //
             | ref<Debug>                    //
             | (ref<Precursor> + !lit<"[">)  //
             | ref<ConditionalCheck>         //
             | ref<Check>                    //
             | ref<Retry>                    //
             | ref<InlineSeparate>           //
             | ref<Iterator>                 //
             |
             (!(lit<"+"> | lit<"-"> | lit<"["> | ikw<"if", "across", "once">)+(
                 ref<Assignment> | (create<ast::ExprInstruction>(
                                        assign<&ast::ExprInstruction::value>(
                                            ref<NonObjectCall> | ref<Call> |
                                            OrCursor<ref<QualifiedCall>>)) +
                                    !lit<"[">)))> {};

  // ---- Notes ----

  struct NoteItem : rule<ref<NAME> | ref<BASIC_STRING> | ref<VERBATIM_STRING> |
                         ref<CHAR_CONST> | ref<INTEGER> | ref<REAL> |
                         ikw<"true", "false">> {};

  struct NoteEntry : rule<assign<&ast::NoteEntry::name>(ref<NAME>) + lit<":"> +
                          some(append<&ast::NoteEntry::values>(ref<NoteItem>),
                               lit<",">, trailing)> {};

  struct NotesRule
      : rule<ikw<"note"> + many(append<&ast::Notes::entries>(ref<NoteEntry>) +
                                many(lit<";">))> {};

  // ---- Feature declarations ----

  struct Alias
      : rule<ikw<"alias"> + assign<&ast::Alias::text>(ref<ManifestString>) +
             option(flag<&ast::Alias::convert>(ikw<"convert">))> {};

  struct NewFeatureName
      : rule<option(flag<&ast::NewFeatureName::frozen>(ikw<"frozen">)) +
             assign<&ast::NewFeatureName::name>(ref<NAME>) +
             many(append<&ast::NewFeatureName::aliases>(ref<Alias>))> {};

  struct RoutineBody
      : rule<option(ikw<"require"> +
                    option(flag<&ast::RoutineBody::requireElse>(ikw<"else">)) +
                    assign<&ast::RoutineBody::precondition>(ref<Assertion>)) +
             option(ikw<"local"> + many(append<&ast::RoutineBody::locals>(
                                            ref<EntityDeclGroup>),
                                        many(lit<";">))) +
             ((assign<&ast::RoutineBody::kind>(ikw<"deferred">))  //
              | (assign<&ast::RoutineBody::kind>(ikw<"do">) +
                 assign<&ast::RoutineBody::body>(ref<Compound>))  //
              | (assign<&ast::RoutineBody::kind>(ikw<"once">) +
                 option(lit<"("> +
                        some(append<&ast::RoutineBody::onceKeys>(
                                 ref<ManifestString>),
                             lit<",">) +
                        lit<")">) +
                 assign<&ast::RoutineBody::body>(ref<Compound>))  //
              | (assign<&ast::RoutineBody::kind>(ikw<"external">) +
                 assign<&ast::RoutineBody::externalLanguage>(
                     ref<ManifestString>) +
                 option(ikw<"alias"> +
                        assign<&ast::RoutineBody::externalAliasName>(
                            ref<ManifestString>)))  //
              | (assign<&ast::RoutineBody::kind>(ikw<"attribute">) +
                 assign<&ast::RoutineBody::body>(ref<Compound>))) +
             option(ikw<"ensure"> +
                    option(flag<&ast::RoutineBody::ensureThen>(ikw<"then">)) +
                    assign<&ast::RoutineBody::postcondition>(ref<Assertion>) +
                    option(ikw<"only"> +
                           some(append<&ast::RoutineBody::postOnly>(ref<NAME>),
                                lit<",">))) +
             option(ikw<"rescue"> +
                    assign<&ast::RoutineBody::rescueBody>(ref<Compound>)) +
             ikw<"end">> {};

  struct FeatureValue
      : rule<option(lit<"="> + assign<&ast::FeatureValue::explicitValue>(
                                   ref<ManifestValue>)) +
             option(ikw<"obsolete"> +
                    assign<&ast::FeatureValue::obsoleteMessage>(
                        ref<ManifestString>)) +
             option(assign<&ast::FeatureValue::body>(ref<RoutineBody>)) +
             option(lit<"="> +
                    flag<&ast::FeatureValue::unique>(ikw<"unique">))> {};

  struct FeatureDeclaration
      : rule<some(append<&ast::FeatureDeclaration::names>(ref<NewFeatureName>),
                  lit<",">) +
             option(lit<"("> +
                    many(append<&ast::FeatureDeclaration::args>(
                             ref<EntityDeclGroup>),
                         many(lit<";">)) +
                    lit<")">) +
             option(lit<":"> +
                    assign<&ast::FeatureDeclaration::type>(ref<Type>) +
                    option(ikw<"assign"> +
                           assign<&ast::FeatureDeclaration::assignerName>(
                               ref<NAME>))) +
             option(assign<&ast::FeatureDeclaration::notes>(ref<NotesRule>)) +
             assign<&ast::FeatureDeclaration::value>(ref<FeatureValue>)> {};

  struct FeatureClause
      : rule<ikw<"feature"> +
             option(lit<"{"> +
                    many(append<&ast::FeatureClause::clients>(ref<NAME>),
                         lit<",">) +
                    lit<"}">) +
             many(lit<";">) +
             many(append<&ast::FeatureClause::features>(
                      ref<FeatureDeclaration>) +
                  many(lit<";">))> {};

  // ---- Inheritance ----

  struct RenamePair
      : rule<assign<&ast::RenamePair::from>(ref<NAME>) + ikw<"as"> +
             assign<&ast::RenamePair::to>(ref<NAME>) +
             many(append<&ast::RenamePair::toAliases>(ref<Alias>))> {};

  struct ExportItem
      : rule<lit<"{"> +
             many(append<&ast::ExportItem::clients>(ref<NAME>), lit<",">) +
             lit<"}"> +
             (flag<&ast::ExportItem::all>(ikw<"all">)  //
              |
              many(append<&ast::ExportItem::features>(ref<NAME>), lit<",">))> {
  };

  struct Parent
      : rule<assign<&ast::Parent::type>(ref<Type>) +
             option(many((ikw<"undefine"> +
                          some(append<&ast::Parent::undefineNames>(ref<NAME>),
                               lit<",">))  //
                         | (ikw<"redefine"> +
                            some(append<&ast::Parent::redefineNames>(ref<NAME>),
                                 lit<",">))  //
                         | (ikw<"rename"> +
                            some(append<&ast::Parent::renames>(ref<RenamePair>),
                                 lit<",">))  //
                         | (ikw<"export"> +
                            some(append<&ast::Parent::exports>(ref<ExportItem>),
                                 lit<";">) +
                            many(lit<";">))  //
                         | (ikw<"select"> +
                            some(append<&ast::Parent::selectNames>(ref<NAME>),
                                 lit<",">))) +
                    ikw<"end">)> {};

  struct InheritClause
      : rule<ikw<"inherit"> +
             option(
                 lit<"{"> +
                 assign<&ast::InheritClause::nonConformanceClass>(ref<NAME>) +
                 lit<"}">) +
             some(append<&ast::InheritClause::parents>(ref<Parent>),
                  many(lit<";">)) +
             many(lit<";">)> {};

  struct CreationClause
      : rule<ikw<"create"> +
             option(lit<"{"> +
                    many(append<&ast::CreationClause::clients>(ref<NAME>),
                         lit<",">) +
                    lit<"}">) +
             many(append<&ast::CreationClause::procedures>(ref<NAME>),
                  lit<",">)> {};

  struct ConverterItem
      : rule<assign<&ast::Converter::name>(ref<NAME>) +
             ((lit<"("> + lit<"{"> +
               many(append<&ast::Converter::types>(ref<Type>), lit<",">) +
               lit<"}"> + lit<")">)  //
              | (flag<&ast::Converter::isQuery>(lit<":">) + lit<"{"> +
                 many(append<&ast::Converter::types>(ref<Type>), lit<",">) +
                 lit<"}">))> {};

  struct GenericConstraint
      : rule<assign<&ast::GenericConstraint::type>(ref<Type>) +
             option(
                 ikw<"rename"> +
                 some(append<&ast::GenericConstraint::renames>(ref<RenamePair>),
                      lit<",">) +
                 ikw<"end">)> {};

  struct FormalGeneric
      : rule<many(append<&ast::FormalGeneric::modifiers>(
                 ikw<"frozen", "reference">)) +
             option(flag<&ast::FormalGeneric::question>(lit<"?">)) +
             assign<&ast::FormalGeneric::name>(ref<NAME>) +
             option(
                 lit<"->"> +
                 (append<&ast::FormalGeneric::constraints>(
                      ref<GenericConstraint>) |
                  (lit<"{"> +
                   some(append<&ast::FormalGeneric::constraints>(
                            ref<GenericConstraint>),
                        lit<",">) +
                   lit<"}">)) +
                 option(ikw<"create"> +
                        some(append<&ast::FormalGeneric::creators>(ref<NAME>),
                             lit<",">) +
                        ikw<"end">))> {};

  static constexpr auto PlainHeaderMark =
      ikw<"deferred", "expanded", "frozen", "external">;

  // ---- Class ----

  struct ClassDecl
      : rule<option(assign<&ast::ClassDecl::notesTop>(ref<NotesRule>)) +
             many(append<&ast::ClassDecl::headerMarks>(PlainHeaderMark) |
                  (append<&ast::ClassDecl::headerMarks>(ikw<"once">) +
                   option(lit<"("> +
                          some(append<&ast::ClassDecl::onceKeys>(
                                   ref<ManifestString>),
                               lit<",">) +
                          lit<")">))) +
             ikw<"class"> + assign<&ast::ClassDecl::name>(ref<NAME>) +
             option(lit<"["> +
                    some(append<&ast::ClassDecl::generics>(ref<FormalGeneric>),
                         lit<",">) +
                    lit<"]">) +
             option(ikw<"obsolete"> + assign<&ast::ClassDecl::obsoleteMessage>(
                                          ref<ManifestString>)) +
             option(some(
                 append<&ast::ClassDecl::inheritance>(ref<InheritClause>))) +
             option(
                 some(append<&ast::ClassDecl::creators>(ref<CreationClause>))) +
             option(ikw<"convert"> + some(append<&ast::ClassDecl::converters>(
                                              ref<ConverterItem>),
                                          lit<",">)) +
             option(
                 some(append<&ast::ClassDecl::features>(ref<FeatureClause>))) +
             option(assign<&ast::ClassDecl::notesMid>(ref<NotesRule>)) +
             option(
                 ikw<"invariant"> +
                 assign<&ast::ClassDecl::invariant>(ref<Assertion>) +
                 option(assign<&ast::ClassDecl::notesBottom>(ref<NotesRule>))) +
             ikw<"end">> {};

  using entry = ClassDecl;
  using ignored = WS;
  using hidden = list<COMMENT>;
};

}  // namespace eiffel
