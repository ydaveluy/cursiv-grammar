#pragma once

#include <string_view>
#include <unordered_set>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "pike/ast.hpp"

namespace pike_enum {
namespace a = pike::ast;
template <class T>
const T* as(const cursiv::AstNode* node) {
  return cursiv::ast_cast<T>(node);
}

inline void run(const auto& language) {
  const auto wholeTree = [&](const auto& result) {
    std::unordered_set<const cursiv::AstNode*> seen;
    bool owned = result.value && !result.value->parent;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            const bool contained =
                node.cstNodeId < result.cst().size() &&
                child.cstNodeId < result.cst().size() &&
                result.cst().contains(node.cstNodeId, child.cstNodeId);

            owned &= child.parent == &node && contained;
            self(self, child);
          });
    };
    if (result.value) walk(walk, *result.value);
    CHECK(owned && seen.size() == result.nodes().size());
  };
  struct Case {
    const char* name;
    const char* source;
    bool clean;
  };
  const Case cases[] = {
      {"named", "enum E { A, B }", true},
      {"anonymous-semicolons", "enum { A, B };;", true},
      {"qualified-type", "class C { public enum E { A, B } } C.E value;", true},
      {"empty", "enum Empty {}", true},
      {"holes", "enum E { , A, , B, }", true},
      {"only-holes", "enum E {,,,}", true},
      {"arithmetic", "enum E { A=1, B=A+2, C }", true},
      {"signed-shift", "enum E { A=-2, B, C=1<<4 }", true},
      {"string-values", "enum E { A=\"a\", B=\"b\" }", true},
      {"float-values", "enum E { A=1.5, B=2.5 }", true},
      {"constant-expression", "constant E = enum { A=1, B=2 };", true},
      {"parenthesized-expression", "constant E = (enum { A, B });", true},
      {"local-constant", "void f(){ constant E = enum { A=1, B=2 }; }", true},
      {"local-expression", "void f(){ enum E { A, B }; }", true},
      {"nested-class", "class Outer { class Inner { enum E { A, B } } }", true},
      {"named-variable-type", "enum E { A, B } E value;", true},
      {"named-array-type", "enum E { A, B } array(E) values;", true},
      {"named-typedef-type", "enum E { A, B } typedef E Alias;", true},
      {"named-function-type",
       "enum E { A, B } E identity(E value){ return value; }", true},
      {"cast-observation", "enum E { A=1, B=2 } int f(){ return (E)A; }",
       false},
      {"missing-open", "enum E A, B }", false},
      {"missing-close", "enum E { A, B", false},
      {"missing-value", "enum E { A= }", false},
      {"reserved-member", "enum E { if }", false},
      {"missing-comma", "enum E { A B }", false},
  };
  for (const auto& test : cases) {
    const auto result = language.parser->parse(test.source, cursiv::kNoCancel);
    const bool clean = result.accepted && !result.cst().recovered() &&
                       result.diagnostics.empty() && result.value;
    const std::string_view name(test.name);
    CHECK(clean == test.clean);

    if (!clean || !test.clean) continue;
    CHECK(result.cst().text() == test.source);
    wholeTree(result);

    std::vector<const a::EnumExpr*> enums;
    std::vector<const a::EnumDefinition*> definitions;
    std::vector<const a::NamedType*> namedTypes;
    for (const auto* node : result.nodes()) {
      if (const auto* value = as<a::EnumExpr>(node)) enums.push_back(value);
      if (const auto* value = as<a::EnumDefinition>(node))
        definitions.push_back(value);
      if (const auto* value = as<a::NamedType>(node))
        namedTypes.push_back(value);
    }
    CHECK(enums.size() == 1);
    if (enums.size() != 1) continue;
    const auto* value = enums[0];
    const bool expression =
        name == "constant-expression" || name == "parenthesized-expression" ||
        name == "local-constant" || name == "local-expression";
    CHECK(definitions.size() == (expression ? 0u : 1u));
    if (!definitions.empty()) {
      const auto* def = definitions[0];
      CHECK(def->value == value && value->parent == def);
      if (name == "qualified-type") {
        CHECK(def->modifiers.size() == 1 &&
              def->modifiers[0] == a::Modifier::Public);
      } else
        CHECK(def->modifiers.empty());
    } else
      CHECK(!as<a::EnumDefinition>(value->parent));
    const bool anonymous =
        name == "anonymous-semicolons" || name == "constant-expression" ||
        name == "parenthesized-expression" || name == "local-constant";
    CHECK(value->name == (anonymous ? "" : name == "empty" ? "Empty" : "E"));
    const std::size_t count = name == "empty" || name == "only-holes" ? 0u
                              : name == "arithmetic" || name == "signed-shift"
                                  ? 3u
                                  : 2u;
    CHECK(value->entries.size() == count);
    if (value->entries.size() == count) {
      for (std::size_t i = 0; i < count; ++i) {
        CHECK(value->entries[i] &&
              value->entries[i]->name == (i == 0   ? "A"
                                          : i == 1 ? "B"
                                                   : "C") &&
              value->entries[i]->parent == value);
      }
      const auto number = [&](const a::Expr* expr, std::string_view spelling) {
        const auto* n = as<a::NumberLit>(expr);
        return n && n->value == spelling;
      };
      if (name == "arithmetic") {
        const auto* sum = as<a::BinaryExpr>(value->entries[1]->value);
        const auto* first =
            sum ? as<a::ConstantIdentifier>(sum->left) : nullptr;
        CHECK(number(value->entries[0]->value, "1") && sum &&
              sum->op == a::BinOp::Add && first && first->parts.size() == 1 &&
              first->parts[0] == "A" && number(sum->right, "2") &&
              !value->entries[2]->value);
      } else if (name == "signed-shift") {
        const auto* minus = as<a::UnaryExpr>(value->entries[0]->value);
        const auto* shift = as<a::BinaryExpr>(value->entries[2]->value);
        CHECK(minus && minus->op == "-" && number(minus->operand, "2") &&
              !value->entries[1]->value && shift &&
              shift->op == a::BinOp::ShiftLeft && number(shift->left, "1") &&
              number(shift->right, "4"));
      } else if (name == "string-values") {
        const auto* first = as<a::StringLit>(value->entries[0]->value);
        const auto* second = as<a::StringLit>(value->entries[1]->value);
        CHECK(first && second && first->pieces.size() == 1 &&
              second->pieces.size() == 1 && first->pieces[0] == "\"a\"" &&
              second->pieces[0] == "\"b\"");
      } else if (name == "float-values") {
        const auto* first = as<a::FloatLit>(value->entries[0]->value);
        const auto* second = as<a::FloatLit>(value->entries[1]->value);
        CHECK(first && second && first->value == 1.5 && second->value == 2.5);
      } else if (name == "constant-expression" || name == "local-constant") {
        CHECK(number(value->entries[0]->value, "1") &&
              number(value->entries[1]->value, "2"));
      } else {
        for (const auto* entry : value->entries) CHECK(!entry->value);
      }
    }
    const std::size_t expectedNames =
        name == "qualified-type" || name == "named-variable-type" ||
                name == "named-array-type" || name == "named-typedef-type"
            ? 1u
        : name == "named-function-type" ? 2u
                                        : 0u;
    CHECK(namedTypes.size() == expectedNames);
    for (const auto* type : namedTypes) {
      const auto* id = type->name;
      CHECK(id && id->parent == type && !type->pointer);
      if (!id) continue;
      if (name == "qualified-type")
        CHECK(id->parts.size() == 2 && id->parts[0] == "C" &&
              id->parts[1] == "E");
      else
        CHECK(id->parts.size() == 1 && id->parts[0] == "E");
    }
    if (name == "local-expression") {
      bool found = false;
      for (const auto* node : result.nodes()) {
        const auto* statement = as<a::ExprStatement>(node);
        const auto* comma =
            statement ? as<a::CommaExpr>(statement->expr) : nullptr;
        found |= comma && comma->items.size() == 1 && comma->items[0] == value;
      }
      CHECK(found);
    }
  }
  // Primary grammar cast/type distinction: an ordinary parenthesized name
  // must not turn into a named-type cast when identifier_type is introduced.
  const auto parentheses = cursiv::test::expectCleanParse(
      *language.parser, "int f(int x){return (x)+1;}", "parentheses-control");
  const a::BinaryExpr* sum = nullptr;
  unsigned casts = 0;
  for (const auto* node : parentheses.nodes()) {
    if (const auto* n = as<a::BinaryExpr>(node)) sum = n;
    casts += as<a::CastExpr>(node) != nullptr;
  }
  CHECK(sum && sum->op == a::BinOp::Add && as<a::ParenExpr>(sum->left));
  CHECK(casts == 0);
  wholeTree(parentheses);
}
}  // namespace pike_enum
