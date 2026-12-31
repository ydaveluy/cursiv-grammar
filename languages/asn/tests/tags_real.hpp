#pragma once

#include <initializer_list>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>

#include "asn/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace asn_tests {
namespace ast = asn::ast;

inline void parents(const auto& language, const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
    const bool unseen = seen.insert(&node).second;
    CHECK(unseen);
    if (!unseen) return;
    language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          CHECK(child.parent == &node);
          CHECK(parsed.cst().contains(node.cstNodeId, child.cstNodeId));
          self(self, child);
        });
  };
  visit(visit, *parsed.value);
  CHECK(seen.size() == parsed.nodes().size());
}

inline const ast::Decl* find(const ast::Module& module, std::string_view name) {
  for (const auto* declaration : module.assignments)
    if (declaration && declaration->name == name) return declaration;
  return nullptr;
}

inline const ast::Type* type(const ast::Module& module, std::string_view name) {
  const auto* assignment =
      cursiv::ast_cast<ast::TypeAssignment>(find(module, name));
  return assignment ? assignment->type : nullptr;
}

inline const ast::Value* value(const ast::Module& module,
                               std::string_view name) {
  const auto* assignment =
      cursiv::ast_cast<ast::ValueAssignment>(find(module, name));
  return assignment ? assignment->value : nullptr;
}

inline bool integer(const ast::Value* value, std::string_view text) {
  const auto* number = cursiv::ast_cast<ast::IntegerValue>(value);
  return number && number->text == text;
}

inline void tagsAndReal(const auto& language) {
  const std::string source = R"asn(
Other DEFINITIONS ::= BEGIN
tagNumber INTEGER ::= 7
m INTEGER ::= 1
b INTEGER ::= 2
e INTEGER ::= -4
END
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IMPORTS tagNumber,m,b,e FROM Other;
tag INTEGER ::= 3
A ::= [0] INTEGER (1..9)
B ::= [APPLICATION 3] IMPLICIT OCTET STRING
C ::= [PRIVATE tag] EXPLICIT [TAG: 8] BOOLEAN
D ::= SEQUENCE {
  a [1] REAL DEFAULT { mantissa -25, base 10, exponent -1 },
  b [2] CHOICE { i INTEGER, n NULL } OPTIONAL
}
r REAL ::= { mantissa -25, base 10, exponent -1 }
binary [7] IMPLICIT REAL ::= { mantissa 1, base 2, exponent -1074 }
external [Other.tagNumber] REAL ::= { mantissa Other.m, base Other.b, exponent Other.e }
positive REAL ::= PLUS-INFINITY
negative REAL ::= MINUS-INFINITY
nan REAL ::= NOT-A-NUMBER
zero REAL ::= 0
minusZero REAL ::= -0
mantissa OBJECT IDENTIFIER ::= { iso(1) }
oid OBJECT IDENTIFIER ::= { mantissa 1 }
ordinary SEQUENCE { mantissa INTEGER, base INTEGER, exponent INTEGER } ::=
  { mantissa 1, base 3, exponent 0 }
END
)asn";
  const auto parsed =
      cursiv::test::expectCleanParse(*language.parser, source, source);
  parents(language, parsed);
  const auto* modules = cursiv::ast_cast<ast::Modules>(parsed.value);
  REQUIRE(modules);
  REQUIRE(modules->modules.size() == 2);
  const auto& module = *modules->modules[1];
  CHECK(module.tagDefault == ast::TagMode::automatic_);
  REQUIRE(module.assignments.size() == 16);
  REQUIRE(modules->modules[0]->assignments.size() == 4);
  const auto* a = cursiv::ast_cast<ast::TaggedType>(type(module, "A"));
  const auto* aInner =
      a ? cursiv::ast_cast<ast::IntegerType>(a->inner) : nullptr;
  const auto* b = cursiv::ast_cast<ast::TaggedType>(type(module, "B"));
  const auto* c = cursiv::ast_cast<ast::TaggedType>(type(module, "C"));
  const auto* cNumber =
      c ? cursiv::ast_cast<ast::NameValue>(c->number) : nullptr;
  const auto* inner = c ? cursiv::ast_cast<ast::TaggedType>(c->inner) : nullptr;
  REQUIRE(a);
  CHECK(a->tagClass == ast::TagClass::contextSpecific);
  CHECK(a->mode == ast::TagMode::none_);
  REQUIRE(!a->explicitEncodingReference);
  REQUIRE(integer(a->number, "0"));
  REQUIRE(aInner);
  REQUIRE(aInner->constraints.size() == 1);
  REQUIRE(b);
  CHECK(b->tagClass == ast::TagClass::application);
  CHECK(b->mode == ast::TagMode::implicit_);
  REQUIRE(integer(b->number, "3"));
  REQUIRE(cursiv::ast_cast<ast::OctetStringType>(b->inner));
  REQUIRE(c);
  CHECK(c->tagClass == ast::TagClass::private_);
  CHECK(c->mode == ast::TagMode::explicit_);
  REQUIRE(cNumber);
  CHECK(cNumber->name == "tag");
  CHECK(cNumber->moduleRef.empty());
  REQUIRE(inner);
  REQUIRE(inner->explicitEncodingReference);
  REQUIRE(integer(inner->number, "8"));
  REQUIRE(cursiv::ast_cast<ast::BooleanType>(inner->inner));
  const auto* r = cursiv::ast_cast<ast::CompositeRealValue>(value(module, "r"));
  const auto* binary =
      cursiv::ast_cast<ast::CompositeRealValue>(value(module, "binary"));
  const auto* external =
      cursiv::ast_cast<ast::ValueAssignment>(find(module, "external"));
  const auto* externalType =
      external ? cursiv::ast_cast<ast::TaggedType>(external->type) : nullptr;
  const auto* externalTag =
      externalType ? cursiv::ast_cast<ast::NameValue>(externalType->number)
                   : nullptr;
  const auto* externalValue =
      external ? cursiv::ast_cast<ast::CompositeRealValue>(external->value)
               : nullptr;
  const auto* externalMantissa =
      externalValue ? cursiv::ast_cast<ast::NameValue>(externalValue->mantissa)
                    : nullptr;
  const auto* externalBase =
      externalValue ? cursiv::ast_cast<ast::NameValue>(externalValue->base)
                    : nullptr;
  const auto* externalExponent =
      externalValue ? cursiv::ast_cast<ast::NameValue>(externalValue->exponent)
                    : nullptr;
  REQUIRE(r);
  REQUIRE(integer(r->mantissa, "-25"));
  REQUIRE(integer(r->base, "10"));
  REQUIRE(integer(r->exponent, "-1"));
  REQUIRE(binary);
  REQUIRE(integer(binary->base, "2"));
  REQUIRE(integer(binary->exponent, "-1074"));
  REQUIRE(externalTag);
  CHECK(externalTag->moduleRef == "Other");
  CHECK(externalTag->name == "tagNumber");
  REQUIRE(externalMantissa);
  CHECK(externalMantissa->moduleRef == "Other");
  CHECK(externalMantissa->name == "m");
  REQUIRE(externalBase);
  CHECK(externalBase->moduleRef == "Other");
  CHECK(externalBase->name == "b");
  REQUIRE(externalExponent);
  CHECK(externalExponent->moduleRef == "Other");
  CHECK(externalExponent->name == "e");
  const auto* sequence = cursiv::ast_cast<ast::SequenceType>(type(module, "D"));
  const auto* defaultValue = sequence && sequence->components.size() == 2
                                 ? cursiv::ast_cast<ast::CompositeRealValue>(
                                       sequence->components[0]->default_)
                                 : nullptr;
  const auto* choiceTag = sequence && sequence->components.size() == 2
                              ? cursiv::ast_cast<ast::TaggedType>(
                                    sequence->components[1]->item->type)
                              : nullptr;
  const auto* plus =
      cursiv::ast_cast<ast::SpecialRealValue>(value(module, "positive"));
  const auto* minus =
      cursiv::ast_cast<ast::SpecialRealValue>(value(module, "negative"));
  const auto* nan =
      cursiv::ast_cast<ast::SpecialRealValue>(value(module, "nan"));
  const auto* oid =
      cursiv::ast_cast<ast::ObjectIdentifierValue>(value(module, "oid"));
  const auto* ordinary =
      cursiv::ast_cast<ast::CompositeRealValue>(value(module, "ordinary"));
  REQUIRE(defaultValue);
  REQUIRE(integer(defaultValue->mantissa, "-25"));
  REQUIRE(choiceTag);
  CHECK(choiceTag->mode == ast::TagMode::none_);
  REQUIRE(cursiv::ast_cast<ast::ChoiceType>(choiceTag->inner));
  REQUIRE(plus);
  CHECK(plus->kind == ast::SpecialReal::plusInfinity);
  REQUIRE(minus);
  CHECK(minus->kind == ast::SpecialReal::minusInfinity);
  REQUIRE(nan);
  CHECK(nan->kind == ast::SpecialReal::notANumber);
  REQUIRE(integer(value(module, "zero"), "0"));
  REQUIRE(integer(value(module, "minusZero"), "-0"));
  REQUIRE(ordinary);
  REQUIRE(integer(ordinary->base, "3"));
  REQUIRE(oid);
  REQUIRE(oid->components.size() == 2);
  CHECK(oid->components[0]->name == "mantissa");
  CHECK(oid->components[1]->value == "1");
  CHECK(cursiv::test::validationHelper(language, source).diagnostics.empty());

  for (const char* body :
       {"T ::= [TAG: APPLICATION 214748364812345678901234567890] INTEGER",
        "T ::= [0] IMPLICIT [1] EXPLICIT CHOICE { a INTEGER }",
        "C ::= [1] EXPLICIT CHOICE { a INTEGER } T ::= [0] IMPLICIT C",
        "C ::= CHOICE { a INTEGER } T ::= [0] EXPLICIT C",
        "R ::= REAL S ::= [0] R v S ::= 17",
        "r REAL ::= { mantissa 123456789012345678901234567890, base 10, "
        "exponent -999999999999999999999999999 }"}) {
    const std::string text =
        std::string("M DEFINITIONS EXPLICIT TAGS ::= BEGIN ") + body + " END";
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, text, text);
    parents(language, result);
    CHECK(cursiv::test::validationHelper(language, text).diagnostics.empty());
  }
  for (const char* body :
       {"T ::= [] INTEGER", "T ::= [-1] INTEGER", "T ::= [APPLICATION] INTEGER",
        "T ::= [CONTEXT 1] INTEGER", "T ::= [0] AUTOMATIC INTEGER",
        "T ::= [0 1] INTEGER", "T ::= [0]", "T ::= [0 IMPLICIT INTEGER",
        "v REAL ::= { mantissa 1, base 2, exponent }",
        "v REAL ::= { mantissa 1,, base 2, exponent 0 }",
        "v REAL ::= { mantissa 1, base 2, exponent 0, }",
        "v REAL ::= { mantissa 1, base 2, exp 0 }",
        "v REAL ::= { base 2, mantissa 1, exponent 0 }"}) {
    const std::string text =
        std::string("M DEFINITIONS ::= BEGIN ") + body + " END";
    const auto result = language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  const std::pair<const char*, const char*> invalidValues[] = {
      {"T ::= [UNIVERSAL 3] INTEGER", "asn.universal-tag"},
      {"T ::= [0] IMPLICIT CHOICE { a INTEGER }", "asn.implicit-choice"},
      {"C ::= CHOICE { a INTEGER } A ::= C T ::= [0] IMPLICIT A",
       "asn.implicit-choice"},
      {"C{X} ::= CHOICE { a X } T ::= [0] IMPLICIT C{INTEGER}",
       "asn.implicit-choice"},
      {"R ::= REAL S ::= [0] R v S ::= TRUE", "asn.real-value"},
      {"R ::= REAL v R ::= { mantissa 1, base 3, exponent 0 }", "asn.real-base"},
      {"R ::= REAL T ::= SEQUENCE { x R DEFAULT FALSE }", "asn.real-value"},
      {"v REAL ::= { mantissa 0, base 2, exponent 0 }", "asn.real-mantissa"},
      {"v [0] REAL ::= { mantissa -0, base 10, exponent 0 }",
       "asn.real-mantissa"},
      {"v REAL ::= { mantissa 1, base 3, exponent 0 }", "asn.real-base"},
      {"v REAL ::= { mantissa 1 base 2 exponent 0 }", "asn.real-value"},
      {"v REAL ::= TRUE", "asn.real-value"},
      {"T ::= SEQUENCE { a [0] REAL DEFAULT { mantissa 1, base 4, exponent 0 } "
       "}",
       "asn.real-base"},
      {"C ::= CLASS { &v REAL DEFAULT { mantissa 1, base 4, exponent 0 } }",
       "asn.real-base"}};
  for (const auto& [body, code] : invalidValues) {
    const std::string text =
        std::string("M DEFINITIONS ::= BEGIN ") + body + " END";
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, text, text);
    parents(language, result);
    bool found = false;
    for (const auto& diagnostic :
         cursiv::test::validationHelper(language, text).diagnostics)
      found |= diagnostic.code && diagnostic.code->isString() &&
               diagnostic.code->string() == code;
    CHECK(found);
  }
}
}  // namespace asn_tests
