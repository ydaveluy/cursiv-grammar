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
      ikw<"across"> | ikw<"agent"> | ikw<"alias"> | ikw<"all"> | ikw<"and"> |
      ikw<"as"> | ikw<"assign"> | ikw<"attached"> | ikw<"attribute"> |
      ikw<"check"> | ikw<"class"> | ikw<"convert"> | ikw<"create"> |
      ikw<"current"> | ikw<"debug"> | ikw<"deferred"> | ikw<"detachable"> |
      ikw<"do"> | ikw<"else"> | ikw<"elseif"> | ikw<"end"> | ikw<"ensure"> |
      ikw<"expanded"> | ikw<"export"> | ikw<"external"> | ikw<"false"> |
      ikw<"feature"> | ikw<"from"> | ikw<"frozen"> | ikw<"if"> |
      ikw<"implies"> | ikw<"inherit"> | ikw<"inspect"> | ikw<"invariant"> |
      ikw<"is"> | ikw<"like"> | ikw<"local"> | ikw<"loop"> | ikw<"not"> |
      ikw<"note"> | ikw<"obsolete"> | ikw<"old"> | ikw<"once"> | ikw<"or"> |
      ikw<"precursor"> | ikw<"pure"> | ikw<"redefine"> | ikw<"reference"> |
      ikw<"rename"> | ikw<"require"> | ikw<"rescue"> | ikw<"result"> |
      ikw<"retry"> | ikw<"select"> | ikw<"separate"> | ikw<"then"> |
      ikw<"true"> | ikw<"undefine"> | ikw<"unique"> | ikw<"until"> |
      ikw<"variant"> | ikw<"void"> | ikw<"when"> | ikw<"xor">;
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
  struct Postfix;
  struct Instruction;

  struct EntityDeclGroup
      : rule<create<ast::EntityDeclGroup>(
            append<&ast::EntityDeclGroup::names>(ref<NAME>) +
            many(lit<","> + append<&ast::EntityDeclGroup::names>(ref<NAME>)) +
            lit<":"> + assign<&ast::EntityDeclGroup::type>(ref<Type>))> {};

  struct Type
      : rule<many(append<&ast::Type::modifiers>(
                 ikw<"attached"> | ikw<"detachable"> | ikw<"separate"> |
                 ikw<"expanded">)) +
             (create<ast::TupleType>(
                  ikw<"tuple"> + lit<"["> +
                  option(append<&ast::TupleType::params>(ref<EntityDeclGroup>) +
                         many(many(lit<";">) + append<&ast::TupleType::params>(
                                                   ref<EntityDeclGroup>))) +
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
                           append<&ast::ClassType::generics>(ref<Type>) +
                           many(lit<","> +
                                append<&ast::ClassType::generics>(ref<Type>)) +
                           lit<"]">)))> {};

  struct ManifestValue : rule<ikw<"true"> | ikw<"false"> | ref<CHAR_CONST> |
                              (option(lit<"+"> | lit<"-">) + ref<REAL>) |
                              (option(lit<"+"> | lit<"-">) + ref<INTEGER>) |
                              ref<BASIC_STRING> | ref<VERBATIM_STRING>> {};

  struct ManifestString : rule<ref<BASIC_STRING> | ref<VERBATIM_STRING>> {};

  struct ManifestConstant
      : rule<create<ast::ManifestConstant>(
            option(lit<"{"> + assign<&ast::ManifestConstant::type>(ref<Type>) +
                   lit<"}">) +
            assign<&ast::ManifestConstant::text>(ref<ManifestValue>))> {};

  struct ManifestTypeOnly
      : rule<create<ast::ManifestConstant>(
            lit<"{"> + assign<&ast::ManifestConstant::type>(ref<Type>) +
            lit<"}">)> {};

  // ---- Expressions ----

  struct Compound;
  struct Variable;
  struct RoutineBody;
  struct QualifiedCall;
  struct Index;

  // The arguments of a call: a `(` after a name always opens them, even on the
  // next line.
  template <auto Called, auto Args, class Actual = Expression>
  static constexpr auto Arguments = option(
      commit(flag<Called>(lit<"(">),
             option(some(append<Args>(ref<Actual>), lit<",">)) + lit<")">));

  struct NonObjectCall
      : rule<create<ast::NonObjectCallExpr>(
            lit<"{"> + assign<&ast::NonObjectCallExpr::type>(ref<Type>) +
            lit<"}"> + lit<"."> +
            assign<&ast::NonObjectCallExpr::member>(ref<NAME>) +
            Arguments<&ast::NonObjectCallExpr::called,
                      &ast::NonObjectCallExpr::args>)> {};

  struct Precursor
      : rule<create<ast::Precursor>(
            ikw<"precursor"> +
            option(lit<"{"> + assign<&ast::Precursor::parentClass>(ref<NAME>) +
                   lit<"}">) +
            Arguments<&ast::Precursor::called, &ast::Precursor::args>)> {};

  struct AgentActual
      : rule<create<ast::AgentActual>(
                 assign<&ast::AgentActual::value>(ref<Expression>))  //
             |
             create<ast::AgentActual>(
                 option(lit<"{"> +
                        assign<&ast::AgentActual::placeholderType>(ref<Type>) +
                        lit<"}">) +
                 flag<&ast::AgentActual::placeholder>(lit<"?">))> {};

  // An expression in parentheses.
  struct Paren
      : rule<create<ast::ParenExpr>(
            lit<"("> + assign<&ast::ParenExpr::inner>(ref<Expression>) +
            lit<")">)> {};

  // What a `$` applies to, or the target of an agent: a name, `Current`,
  // `Result` or an expression in parentheses.
  struct Target : rule<ref<Variable> |
                       create<ast::CurrentExpr>(ikw<"current">) | ref<Paren>> {
  };

  // A named agent, whose target can also be a type as in `agent {A}.f`, or an
  // inline one.
  struct Agent
      : rule<create<ast::Agent>(
            ikw<"agent"> +
            ((option(assign<&ast::Agent::target>(ref<Target> |
                                                 ref<ManifestTypeOnly>) +
                     lit<".">) +
              assign<&ast::Agent::member>(ref<NAME>)) |
             (option(
                  lit<"("> +
                  option(
                      append<&ast::Agent::inlineParams>(ref<EntityDeclGroup>) +
                      many(many(lit<";">) + append<&ast::Agent::inlineParams>(
                                                ref<EntityDeclGroup>))) +
                  lit<")">) +
              option(lit<":"> + assign<&ast::Agent::inlineType>(ref<Type>)) +
              assign<&ast::Agent::inlineBody>(ref<RoutineBody>))) +
            Arguments<&ast::Agent::called, &ast::Agent::args, AgentActual>)> {};

  struct ObjectTest
      : rule<create<ast::ObjectTest>(
            lit<"{"> + assign<&ast::ObjectTest::name>(ref<NAME>) + lit<":"> +
            assign<&ast::ObjectTest::type>(ref<Type>) + lit<"}"> +
            assign<&ast::ObjectTest::value>(ref<Expression>))> {};

  struct CondBranch
      : rule<create<ast::CondBranch>(
            assign<&ast::CondBranch::cond>(ref<Expression>) + ikw<"then"> +
            assign<&ast::CondBranch::value>(ref<Expression>))> {};

  struct Call : rule<create<ast::NameExpr>(
                    assign<&ast::NameExpr::name>(ref<NAME>) +
                    Arguments<&ast::NameExpr::called, &ast::NameExpr::args>)> {
  };

  struct Atom
      : rule<ref<Paren>  //
             | create<ast::ParenTargetExpr>(
                   lit<"(|"> +
                   assign<&ast::ParenTargetExpr::inner>(ref<Expression>) +
                   lit<"|)">)                            //
             | create<ast::CurrentExpr>(ikw<"current">)  //
             | create<ast::ResultExpr>(ikw<"result">)    //
             | create<ast::VoidExpr>(ikw<"void">)        //
             |
             create<ast::AcrossExpr>(
                 ikw<"across"> +
                 assign<&ast::AcrossExpr::source>(ref<Expression>) + ikw<"as"> +
                 assign<&ast::AcrossExpr::varName>(ref<NAME>) +
                 (flag<&ast::AcrossExpr::isAll>(ikw<"all">) |
                  ikw<"some">)+assign<&ast::AcrossExpr::body>(ref<Expression>) +
                 ikw<"end">)  //
             | create<ast::PrecursorExpr>(
                   assign<&ast::PrecursorExpr::value>(ref<Precursor>))  //
             | create<ast::CreationExpr>(
                   ikw<"create"> + lit<"{"> +
                   assign<&ast::CreationExpr::type>(ref<Type>) + lit<"}"> +
                   option(commit(lit<".">,
                                 assign<&ast::CreationExpr::member>(ref<NAME>) +
                                     Arguments<&ast::CreationExpr::called,
                                               &ast::CreationExpr::args>)))  //
             | create<ast::ConditionalExpr>(
                   ikw<"if"> +
                   append<&ast::ConditionalExpr::branches>(ref<CondBranch>) +
                   many(ikw<"elseif"> + append<&ast::ConditionalExpr::branches>(
                                            ref<CondBranch>)) +
                   ikw<"else"> +
                   assign<&ast::ConditionalExpr::elseValue>(ref<Expression>) +
                   ikw<"end">)        //
             | ref<NonObjectCall>     //
             | ref<ManifestConstant>  //
             | create<ast::ManifestArray>(
                   option(lit<"{"> +
                          assign<&ast::ManifestArray::type>(ref<Type>) +
                          lit<"}">) +
                   lit<"<<"> +
                   option(append<&ast::ManifestArray::items>(ref<Expression>) +
                          many(lit<","> + append<&ast::ManifestArray::items>(
                                              ref<Expression>))) +
                   lit<">>">)  //
             | create<ast::ManifestTuple>(
                   lit<"["> +
                   option(append<&ast::ManifestTuple::items>(ref<Expression>) +
                          many(lit<","> + append<&ast::ManifestTuple::items>(
                                              ref<Expression>))) +
                   lit<"]">)  //
             | create<ast::OnceStringExpr>(
                   ikw<"once"> +
                   assign<&ast::OnceStringExpr::text>(ref<ManifestString>))  //
             | ref<Call>> {};

  struct Postfix : rule<ref<Atom> | ref<QualifiedCall> | ref<Index>> {};
  struct QualifiedCall
      : rule<create<ast::QualifiedCall>(
            assign<&ast::QualifiedCall::target>(ref<Postfix>) + lit<"."> +
            assign<&ast::QualifiedCall::member>(ref<NAME>) +
            Arguments<&ast::QualifiedCall::called,
                      &ast::QualifiedCall::args>)> {};
  struct Index
      : rule<create<ast::IndexExpr>(
            assign<&ast::IndexExpr::target>(ref<Postfix>) + lit<"["> +
            option(some(append<&ast::IndexExpr::indices>(ref<Expression>),
                        lit<",">)) +
            lit<"]">)> {};

  struct Address
      : rule<create<ast::AddressExpr>(
            lit<"$"> + assign<&ast::AddressExpr::operand>(ref<Target>))> {};

  // These end with an expression, which takes any `.` or `[` that follows.
  struct Enclosing
      : rule<ref<ObjectTest>  //
             | create<ast::QuantifierExpr>(
                   assign<&ast::QuantifierExpr::kind>(lit<"∀">) +
                   assign<&ast::QuantifierExpr::name>(ref<NAME>) + lit<":"> +
                   assign<&ast::QuantifierExpr::domain>(ref<Expression>) +
                   lit<"¦"> +
                   assign<&ast::QuantifierExpr::body>(ref<Expression>))  //
             | create<ast::QuantifierExpr>(
                   assign<&ast::QuantifierExpr::kind>(lit<"∃">) +
                   assign<&ast::QuantifierExpr::name>(ref<NAME>) + lit<":"> +
                   assign<&ast::QuantifierExpr::domain>(ref<Expression>) +
                   lit<"¦"> +
                   assign<&ast::QuantifierExpr::body>(ref<Expression>))  //
             |
             create<ast::AttachedExpr>(
                 ikw<"attached"> +
                 option(lit<"{"> + assign<&ast::AttachedExpr::type>(ref<Type>) +
                        lit<"}">) +
                 assign<&ast::AttachedExpr::value>(ref<Expression>) +
                 option(ikw<"as"> +
                        assign<&ast::AttachedExpr::asName>(ref<NAME>)))  //
             | create<ast::OnceExpr>(
                   ikw<"once"> +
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
              levels(prefix<ast::UnaryExpr>(ikw<"old"> | ikw<"not"> | lit<"¬"> |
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

  struct Compound : rule<create<ast::Compound> + many(lit<";">) +
                         many(append<&ast::Compound::items>(ref<Instruction>) +
                              many(lit<";">))> {};

  static constexpr auto AssertionBody =
      assign<&ast::AssertionClause::condition>(ref<Expression>) |
      flag<&ast::AssertionClause::isClassMark>(ikw<"class">);
  // The first tokens of a condition: a tag before one is not alone. `once` can
  // also open the body that follows the assertion.
  static constexpr auto ConditionStart =
      ref<ID> | ikw<"tuple"> | ikw<"across"> | ikw<"agent"> | ikw<"attached"> |
      ikw<"create"> | ikw<"current"> | ikw<"false"> | ikw<"if"> | ikw<"not"> |
      ikw<"old"> | ikw<"precursor"> | ikw<"result"> | ikw<"true"> |
      ikw<"void"> | ref<INTEGER> | ref<REAL> | ref<CHAR_CONST> |
      ref<BASIC_STRING> | ref<VERBATIM_STRING> | ref<FREE_OP> | lit<"+"> |
      lit<"-"> | lit<"¬"> | lit<"$"> | lit<"("> | lit<"(|"> | lit<"["> |
      lit<"{"> | lit<"<<"> | lit<"∀"> | lit<"∃">;
  struct AssertionClause
      : rule<AssertionBody | (assign<&ast::AssertionClause::tag>(ref<NAME>) +
                              lit<":"> + (AssertionBody | !ConditionStart))> {};

  struct Assertion
      : rule<create<ast::Assertion> + many(lit<";">) +
             many(append<&ast::Assertion::clauses>(ref<AssertionClause>) +
                  many(lit<";">))> {};

  struct Variable
      : rule<create<ast::ResultExpr>(ikw<"result">) |
             create<ast::NameExpr>(assign<&ast::NameExpr::name>(ref<NAME>))> {};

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
      : rule<create<ast::Assignment>(
            ((assign<&ast::Assignment::target>(ref<Variable>) +
              (lit<":="> | flag<&ast::Assignment::attempt>(lit<"?=">))) |
             (assign<&ast::Assignment::target>(
                  ref<NonObjectCall> |
                  OrCursor<ref<QualifiedCall> | ref<Index>>) +
              lit<":=">)) +
            assign<&ast::Assignment::value>(ref<Expression>))> {};

  struct CreationInstruction
      : rule<create<ast::CreationInstruction>(
            ikw<"create"> +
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
                             &ast::CreationInstruction::args>))> {};

  struct IfBranch
      : rule<create<ast::IfBranch>(
            assign<&ast::IfBranch::cond>(ref<Expression>) + ikw<"then"> +
            assign<&ast::IfBranch::body>(ref<Compound>))> {};

  struct Conditional
      : rule<create<ast::IfInstruction>(
            ikw<"if"> + append<&ast::IfInstruction::branches>(ref<IfBranch>) +
            many(ikw<"elseif"> +
                 append<&ast::IfInstruction::branches>(ref<IfBranch>)) +
            option(ikw<"else"> +
                   assign<&ast::IfInstruction::elseBody>(ref<Compound>)) +
            ikw<"end">)> {};

  struct ChoiceAtom
      : rule<ref<ManifestConstant> | ref<ManifestTypeOnly> |
             ref<NonObjectCall> |
             create<ast::NameExpr>(assign<&ast::NameExpr::name>(ref<NAME>))> {};

  struct Choice
      : rule<create<ast::Choice>(
            assign<&ast::Choice::low>(ref<ChoiceAtom>) +
            option(lit<".."> + assign<&ast::Choice::high>(ref<ChoiceAtom>)))> {
  };

  struct WhenBranch
      : rule<create<ast::WhenBranch>(
            ikw<"when"> + append<&ast::WhenBranch::choices>(ref<Choice>) +
            many(lit<","> + append<&ast::WhenBranch::choices>(ref<Choice>)) +
            ikw<"then"> + assign<&ast::WhenBranch::body>(ref<Compound>))> {};

  struct MultiBranch
      : rule<create<ast::InspectInstruction>(
            ikw<"inspect"> +
            assign<&ast::InspectInstruction::subject>(ref<Expression>) +
            many(append<&ast::InspectInstruction::branches>(ref<WhenBranch>)) +
            option(ikw<"else"> +
                   assign<&ast::InspectInstruction::elseBody>(ref<Compound>)) +
            ikw<"end">)> {};

  // A loop opens with `from` or `across`.
  struct Loop
      : rule<&(ikw<"across"> | ikw<"from">)+create<ast::LoopInstruction>(
            option(
                ikw<"across"> +
                assign<&ast::LoopInstruction::acrossSource>(ref<Expression>) +
                ikw<"as"> +
                assign<&ast::LoopInstruction::acrossVar>(ref<NAME>)) +
            option(ikw<"from"> +
                   assign<&ast::LoopInstruction::initBody>(ref<Compound>)) +
            option(ikw<"invariant"> +
                   assign<&ast::LoopInstruction::invariant>(ref<Assertion>)) +
            option(
                ikw<"variant"> +
                option(
                    assign<&ast::LoopInstruction::variantBeforeTag>(ref<NAME>) +
                    lit<":">) +
                assign<&ast::LoopInstruction::variantBefore>(ref<Expression>)) +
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
            ikw<"end">)> {};

  struct Debug
      : rule<create<ast::DebugInstruction>(
            ikw<"debug"> +
            option(lit<"("> +
                   append<&ast::DebugInstruction::keys>(ref<ManifestString>) +
                   many(lit<","> + append<&ast::DebugInstruction::keys>(
                                       ref<ManifestString>)) +
                   lit<")">) +
            assign<&ast::DebugInstruction::body>(ref<Compound>) + ikw<"end">)> {
  };

  struct NotesRule;

  struct Check
      : rule<create<ast::CheckInstruction>(
            ikw<"check"> +
            assign<&ast::CheckInstruction::assertion>(ref<Assertion>) +
            option(assign<&ast::CheckInstruction::notes>(ref<NotesRule>)) +
            ikw<"end">)> {};

  struct ConditionalCheck
      : rule<create<ast::ConditionalCheckInstruction>(
            ikw<"check"> +
            assign<&ast::ConditionalCheckInstruction::assertion>(
                ref<Assertion>) +
            ikw<"then"> +
            assign<&ast::ConditionalCheckInstruction::body>(ref<Compound>) +
            ikw<"end">)> {};

  struct Retry : rule<create<ast::RetryInstruction>(ikw<"retry">)> {};

  struct InlineSeparateArg
      : rule<create<ast::InlineSeparateArg>(
            assign<&ast::InlineSeparateArg::value>(ref<Expression>) +
            ikw<"as"> + assign<&ast::InlineSeparateArg::name>(ref<NAME>))> {};

  struct InlineSeparate
      : rule<create<ast::InlineSeparateInstruction>(
            ikw<"separate"> +
            append<&ast::InlineSeparateInstruction::args>(
                ref<InlineSeparateArg>) +
            many(lit<","> + append<&ast::InlineSeparateInstruction::args>(
                                ref<InlineSeparateArg>)) +
            ikw<"do"> +
            assign<&ast::InlineSeparateInstruction::body>(ref<Compound>) +
            ikw<"end">)> {};

  struct Iterator
      : rule<create<ast::IteratorInstruction>(
            lit<"⟳"> + assign<&ast::IteratorInstruction::name>(ref<NAME>) +
            lit<":"> +
            assign<&ast::IteratorInstruction::source>(ref<Expression>) +
            lit<"¦"> + assign<&ast::IteratorInstruction::body>(ref<Compound>) +
            lit<"⟲">)> {};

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
             | (!(lit<"+"> | lit<"-"> | lit<"["> | ikw<"if"> | ikw<"across"> |
                  ikw<"once">)+(ref<Assignment> |
                                (create<ast::ExprInstruction>(
                                     assign<&ast::ExprInstruction::value>(
                                         ref<NonObjectCall> | ref<Call> |
                                         OrCursor<ref<QualifiedCall>>)) +
                                 !lit<"[">)))> {};

  // ---- Notes ----

  struct NoteItem : rule<ref<NAME> | ref<BASIC_STRING> | ref<VERBATIM_STRING> |
                         ref<CHAR_CONST> | ref<INTEGER> | ref<REAL> |
                         ikw<"true"> | ikw<"false">> {};

  struct NoteEntry
      : rule<create<ast::NoteEntry>(
            assign<&ast::NoteEntry::name>(ref<NAME>) + lit<":"> +
            append<&ast::NoteEntry::values>(ref<NoteItem>) +
            many(lit<","> + append<&ast::NoteEntry::values>(ref<NoteItem>)) +
            option(lit<",">))> {};

  struct NotesRule : rule<create<ast::Notes> + ikw<"note"> +
                          many(append<&ast::Notes::entries>(ref<NoteEntry>) +
                               many(lit<";">))> {};

  // ---- Feature declarations ----

  struct Alias
      : rule<create<ast::Alias>(
            ikw<"alias"> + assign<&ast::Alias::text>(ref<ManifestString>) +
            option(flag<&ast::Alias::convert>(ikw<"convert">)))> {};

  struct NewFeatureName
      : rule<create<ast::NewFeatureName>(
            option(flag<&ast::NewFeatureName::frozen>(ikw<"frozen">)) +
            assign<&ast::NewFeatureName::name>(ref<NAME>) +
            many(append<&ast::NewFeatureName::aliases>(ref<Alias>)))> {};

  struct RoutineBody
      : rule<create<ast::RoutineBody>(
            option(ikw<"require"> +
                   option(flag<&ast::RoutineBody::requireElse>(ikw<"else">)) +
                   assign<&ast::RoutineBody::precondition>(ref<Assertion>)) +
            option(
                ikw<"local"> +
                option(append<&ast::RoutineBody::locals>(ref<EntityDeclGroup>) +
                       many(many(lit<";">) + append<&ast::RoutineBody::locals>(
                                                 ref<EntityDeclGroup>)))) +
            ((assign<&ast::RoutineBody::kind>(ikw<"deferred">))  //
             | (assign<&ast::RoutineBody::kind>(ikw<"do">) +
                assign<&ast::RoutineBody::body>(ref<Compound>))  //
             |
             (assign<&ast::RoutineBody::kind>(ikw<"once">) +
              option(lit<"("> +
                     append<&ast::RoutineBody::onceKeys>(ref<ManifestString>) +
                     many(lit<","> + append<&ast::RoutineBody::onceKeys>(
                                         ref<ManifestString>)) +
                     lit<")">) +
              assign<&ast::RoutineBody::body>(ref<Compound>))  //
             |
             (assign<&ast::RoutineBody::kind>(ikw<"external">) +
              assign<&ast::RoutineBody::externalLanguage>(ref<ManifestString>) +
              option(ikw<"alias"> +
                     assign<&ast::RoutineBody::externalAliasName>(
                         ref<ManifestString>)))  //
             | (assign<&ast::RoutineBody::kind>(ikw<"attribute">) +
                assign<&ast::RoutineBody::body>(ref<Compound>))) +
            option(ikw<"ensure"> +
                   option(flag<&ast::RoutineBody::ensureThen>(ikw<"then">)) +
                   assign<&ast::RoutineBody::postcondition>(ref<Assertion>) +
                   option(ikw<"only"> +
                          append<&ast::RoutineBody::postOnly>(ref<NAME>) +
                          many(lit<","> + append<&ast::RoutineBody::postOnly>(
                                              ref<NAME>)))) +
            option(ikw<"rescue"> +
                   assign<&ast::RoutineBody::rescueBody>(ref<Compound>)) +
            ikw<"end">)> {};

  struct FeatureValue
      : rule<create<ast::FeatureValue>(
            option(lit<"="> + assign<&ast::FeatureValue::explicitValue>(
                                  ref<ManifestValue>)) +
            option(ikw<"obsolete"> +
                   assign<&ast::FeatureValue::obsoleteMessage>(
                       ref<ManifestString>)) +
            option(assign<&ast::FeatureValue::body>(ref<RoutineBody>)) +
            option(lit<"="> +
                   flag<&ast::FeatureValue::unique>(ikw<"unique">)))> {};

  struct FeatureDeclaration
      : rule<create<ast::FeatureDeclaration>(
            append<&ast::FeatureDeclaration::names>(ref<NewFeatureName>) +
            many(lit<","> +
                 append<&ast::FeatureDeclaration::names>(ref<NewFeatureName>)) +
            option(lit<"("> +
                   option(append<&ast::FeatureDeclaration::args>(
                              ref<EntityDeclGroup>) +
                          many(many(lit<";">) +
                               append<&ast::FeatureDeclaration::args>(
                                   ref<EntityDeclGroup>))) +
                   lit<")">) +
            option(lit<":"> +
                   assign<&ast::FeatureDeclaration::type>(ref<Type>) +
                   option(ikw<"assign"> +
                          assign<&ast::FeatureDeclaration::assignerName>(
                              ref<NAME>))) +
            option(assign<&ast::FeatureDeclaration::notes>(ref<NotesRule>)) +
            assign<&ast::FeatureDeclaration::value>(ref<FeatureValue>))> {};

  struct FeatureClause
      : rule<create<ast::FeatureClause>(
            ikw<"feature"> +
            option(lit<"{"> +
                   option(append<&ast::FeatureClause::clients>(ref<NAME>) +
                          many(lit<","> + append<&ast::FeatureClause::clients>(
                                              ref<NAME>))) +
                   lit<"}">) +
            many(lit<";">) +
            many(
                append<&ast::FeatureClause::features>(ref<FeatureDeclaration>) +
                many(lit<";">)))> {};

  // ---- Inheritance ----

  struct RenamePair
      : rule<create<ast::RenamePair>(
            assign<&ast::RenamePair::from>(ref<NAME>) + ikw<"as"> +
            assign<&ast::RenamePair::to>(ref<NAME>) +
            many(append<&ast::RenamePair::toAliases>(ref<Alias>)))> {};

  struct ExportItem
      : rule<create<ast::ExportItem>(
            lit<"{"> +
            option(
                append<&ast::ExportItem::clients>(ref<NAME>) +
                many(lit<","> + append<&ast::ExportItem::clients>(ref<NAME>))) +
            lit<"}"> +
            (flag<&ast::ExportItem::all>(ikw<"all">)  //
             | option(append<&ast::ExportItem::features>(ref<NAME>) +
                      many(lit<","> +
                           append<&ast::ExportItem::features>(ref<NAME>)))))> {
  };

  struct Parent
      : rule<create<ast::Parent>(
            assign<&ast::Parent::type>(ref<Type>) +
            option(many((ikw<"undefine"> +
                         append<&ast::Parent::undefineNames>(ref<NAME>) +
                         many(lit<","> + append<&ast::Parent::undefineNames>(
                                             ref<NAME>)))  //
                        | (ikw<"redefine"> +
                           append<&ast::Parent::redefineNames>(ref<NAME>) +
                           many(lit<","> + append<&ast::Parent::redefineNames>(
                                               ref<NAME>)))  //
                        | (ikw<"rename"> +
                           append<&ast::Parent::renames>(ref<RenamePair>) +
                           many(lit<","> + append<&ast::Parent::renames>(
                                               ref<RenamePair>)))  //
                        | (ikw<"export"> +
                           append<&ast::Parent::exports>(ref<ExportItem>) +
                           many(lit<";"> + append<&ast::Parent::exports>(
                                               ref<ExportItem>)) +
                           many(lit<";">))  //
                        | (ikw<"select"> +
                           append<&ast::Parent::selectNames>(ref<NAME>) +
                           many(lit<","> + append<&ast::Parent::selectNames>(
                                               ref<NAME>)))) +
                   ikw<"end">))> {};

  struct InheritClause
      : rule<create<ast::InheritClause>(
            ikw<"inherit"> +
            option(lit<"{"> +
                   assign<&ast::InheritClause::nonConformanceClass>(ref<NAME>) +
                   lit<"}">) +
            append<&ast::InheritClause::parents>(ref<Parent>) +
            many(many(lit<";">) +
                 append<&ast::InheritClause::parents>(ref<Parent>)) +
            many(lit<";">))> {};

  struct CreationClause
      : rule<create<ast::CreationClause>(
            ikw<"create"> +
            option(lit<"{"> +
                   option(append<&ast::CreationClause::clients>(ref<NAME>) +
                          many(lit<","> + append<&ast::CreationClause::clients>(
                                              ref<NAME>))) +
                   lit<"}">) +
            option(append<&ast::CreationClause::procedures>(ref<NAME>) +
                   many(lit<","> + append<&ast::CreationClause::procedures>(
                                       ref<NAME>))))> {};

  struct ConverterItem
      : rule<create<ast::Converter>(
            assign<&ast::Converter::name>(ref<NAME>) +
            ((lit<"("> + lit<"{"> +
              option(
                  append<&ast::Converter::types>(ref<Type>) +
                  many(lit<","> + append<&ast::Converter::types>(ref<Type>))) +
              lit<"}"> + lit<")">)  //
             | (flag<&ast::Converter::isQuery>(lit<":">) + lit<"{"> +
                option(append<&ast::Converter::types>(ref<Type>) +
                       many(lit<","> +
                            append<&ast::Converter::types>(ref<Type>))) +
                lit<"}">)))> {};

  struct GenericConstraint
      : rule<create<ast::GenericConstraint>(
            assign<&ast::GenericConstraint::type>(ref<Type>) +
            option(ikw<"rename"> +
                   append<&ast::GenericConstraint::renames>(ref<RenamePair>) +
                   many(lit<","> + append<&ast::GenericConstraint::renames>(
                                       ref<RenamePair>)) +
                   ikw<"end">))> {};

  struct FormalGeneric
      : rule<create<ast::FormalGeneric>(
            many(append<&ast::FormalGeneric::modifiers>(ikw<"frozen"> |
                                                        ikw<"reference">)) +
            option(flag<&ast::FormalGeneric::question>(lit<"?">)) +
            assign<&ast::FormalGeneric::name>(ref<NAME>) +
            option(lit<"->"> +
                   (append<&ast::FormalGeneric::constraints>(
                        ref<GenericConstraint>) |
                    (lit<"{"> +
                     append<&ast::FormalGeneric::constraints>(
                         ref<GenericConstraint>) +
                     many(lit<","> + append<&ast::FormalGeneric::constraints>(
                                         ref<GenericConstraint>)) +
                     lit<"}">)) +
                   option(ikw<"create"> +
                          append<&ast::FormalGeneric::creators>(ref<NAME>) +
                          many(lit<","> + append<&ast::FormalGeneric::creators>(
                                              ref<NAME>)) +
                          ikw<"end">)))> {};

  static constexpr auto PlainHeaderMark =
      ikw<"deferred"> | ikw<"expanded"> | ikw<"frozen"> | ikw<"external">;

  // ---- Class ----

  struct ClassDecl
      : rule<create<ast::ClassDecl> +
             option(assign<&ast::ClassDecl::notesTop>(ref<NotesRule>)) +
             many(append<&ast::ClassDecl::headerMarks>(PlainHeaderMark) |
                  (append<&ast::ClassDecl::headerMarks>(ikw<"once">) +
                   option(
                       lit<"("> +
                       append<&ast::ClassDecl::onceKeys>(ref<ManifestString>) +
                       many(lit<","> + append<&ast::ClassDecl::onceKeys>(
                                           ref<ManifestString>)) +
                       lit<")">))) +
             ikw<"class"> + assign<&ast::ClassDecl::name>(ref<NAME>) +
             option(lit<"["> +
                    append<&ast::ClassDecl::generics>(ref<FormalGeneric>) +
                    many(lit<","> + append<&ast::ClassDecl::generics>(
                                        ref<FormalGeneric>)) +
                    lit<"]">) +
             option(ikw<"obsolete"> + assign<&ast::ClassDecl::obsoleteMessage>(
                                          ref<ManifestString>)) +
             option(some(
                 append<&ast::ClassDecl::inheritance>(ref<InheritClause>))) +
             option(
                 some(append<&ast::ClassDecl::creators>(ref<CreationClause>))) +
             option(ikw<"convert"> +
                    append<&ast::ClassDecl::converters>(ref<ConverterItem>) +
                    many(lit<","> + append<&ast::ClassDecl::converters>(
                                        ref<ConverterItem>))) +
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
