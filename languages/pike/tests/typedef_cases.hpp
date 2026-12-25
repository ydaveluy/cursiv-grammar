#pragma once

#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "pike/ast.hpp"

namespace pike_typedef {
inline void run(const auto& language) {
  namespace a = pike::ast;

  struct Case {
    const char* name;
    const char* source;
    bool clean;
  };
  const Case cases[] = {
      {"int", "typedef int Count;", true},
      {"string", "typedef string Text;", true},
      {"array", "typedef array(int) Counts;", true},
      {"mapping", "typedef mapping(string:int) Lookup;", true},
      {"function", "typedef function(int:int) Callback;", true},
      {"union", "typedef int|string Scalar;", true},
      {"range", "typedef int(0..255) Byte;", true},
      {"public", "public typedef int Count;", true},
      {"modifiers", "private static typedef float Ratio;", true},
      {"class", "class C { typedef int Count; }", true},
      {"nested",
       "class Outer { class Inner { public typedef array(int) Counts; } }",
       true},
      {"multiset", "typedef multiset(string) Set;", true},
      {"object", "typedef object Handle;", true},
      {"sequence", "typedef int Count; typedef string Text;", true},
      {"missing-type", "typedef Count;", false},
      {"missing-name", "typedef int;", false},
      {"missing-semicolon", "typedef int Count", false},
      {"initializer", "typedef int Count=1;", false},
      {"comma-names", "typedef int Count, Other;", false},
      {"local", "void f(){ typedef int Count; }", false},
      {"reserved-name", "typedef int if;", false},
      {"missing-keyword", "int typedef Count;", false},
  };
  for (const auto& c : cases) {
    const auto result = language.parser->parse(c.source, cursiv::kNoCancel);
    const bool clean = result.accepted && !result.cst().recovered() &&
                       result.diagnostics.empty();
    CHECK(clean == c.clean);
    if (!clean || !c.clean) continue;
    unsigned declarations = 0;
    const a::Typedef* def = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* value = cursiv::ast_cast<a::Typedef>(node)) {
        ++declarations;
        if (!def) def = value;
      }
    const std::string_view name(c.name);
    CHECK(def && def->type && declarations == (name == "sequence" ? 2u : 1u));
    std::unordered_set<const cursiv::AstNode*> seen;
    bool owned = result.value && !result.value->parent;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &node &&
                     result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    if (result.value) walk(walk, *result.value);
    CHECK(owned && seen.size() == result.nodes().size());
    if (!def) continue;
    if (name == "public") {
      CHECK(def->modifiers.size() == 1 &&
            def->modifiers[0] == a::Modifier::Public);
    } else if (name == "modifiers") {
      CHECK(def->modifiers.size() == 2 &&
            def->modifiers[0] == a::Modifier::Private &&
            def->modifiers[1] == a::Modifier::Static);
    } else if (name == "nested") {
      CHECK(def->modifiers.size() == 1 &&
            def->modifiers[0] == a::Modifier::Public);
    } else
      CHECK(def->modifiers.empty());
    if (name == "int" || name == "class" || name == "public" ||
        name == "sequence") {
      const auto* type = cursiv::ast_cast<a::SimpleType>(def->type);
      CHECK(def->name == "Count" && type &&
            type->kind == a::SimpleTypeKind::Int);
    } else if (name == "string") {
      const auto* type = cursiv::ast_cast<a::SimpleType>(def->type);
      CHECK(def->name == "Text" && type &&
            type->kind == a::SimpleTypeKind::String);
    } else if (name == "modifiers") {
      const auto* type = cursiv::ast_cast<a::SimpleType>(def->type);
      CHECK(def->name == "Ratio" && type &&
            type->kind == a::SimpleTypeKind::Float);
    } else if (name == "array" || name == "nested") {
      const auto* type = cursiv::ast_cast<a::ArrayType>(def->type);
      const auto* element =
          type ? cursiv::ast_cast<a::SimpleType>(type->element) : nullptr;
      CHECK(def->name == "Counts" && element &&
            element->kind == a::SimpleTypeKind::Int);
    } else if (name == "mapping") {
      const auto* type = cursiv::ast_cast<a::MappingType>(def->type);
      const auto* key =
          type ? cursiv::ast_cast<a::SimpleType>(type->key) : nullptr;
      const auto* value =
          type ? cursiv::ast_cast<a::SimpleType>(type->value) : nullptr;
      CHECK(def->name == "Lookup" && key &&
            key->kind == a::SimpleTypeKind::String && value &&
            value->kind == a::SimpleTypeKind::Int);
    } else if (name == "function") {
      const auto* type = cursiv::ast_cast<a::FunctionType>(def->type);
      CHECK(def->name == "Callback" && type && type->params.size() == 1 &&
            type->returnType);
    } else if (name == "union") {
      const auto* type = cursiv::ast_cast<a::UnionType>(def->type);
      const auto* left =
          type ? cursiv::ast_cast<a::SimpleType>(type->left) : nullptr;
      const auto* right =
          type ? cursiv::ast_cast<a::SimpleType>(type->right) : nullptr;
      CHECK(def->name == "Scalar" && left &&
            left->kind == a::SimpleTypeKind::Int && right &&
            right->kind == a::SimpleTypeKind::String);
    } else if (name == "range") {
      const auto* type = cursiv::ast_cast<a::SimpleType>(def->type);
      CHECK(def->name == "Byte" && type && type->hasRange &&
            type->lower == "0" && type->upper == "255");
    } else if (name == "multiset") {
      const auto* type = cursiv::ast_cast<a::MultisetType>(def->type);
      const auto* element =
          type ? cursiv::ast_cast<a::SimpleType>(type->element) : nullptr;
      CHECK(def->name == "Set" && element &&
            element->kind == a::SimpleTypeKind::String);
    } else if (name == "object")
      CHECK(def->name == "Handle" &&
            cursiv::ast_cast<a::ObjectType>(def->type));
    if (name == "class" || name == "nested") {
      const auto* body = cursiv::ast_cast<a::Program>(def->parent);
      const auto* cls =
          body ? cursiv::ast_cast<a::ClassDef>(body->parent) : nullptr;
      CHECK(cls && cls->name == (name == "class" ? "C" : "Inner") &&
            body->definitions.size() == 1 && body->definitions[0] == def);
    }
  }
}
}  // namespace pike_typedef
