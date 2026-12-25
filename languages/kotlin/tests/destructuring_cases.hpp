#pragma once

#include <initializer_list>
#include <string_view>
#include <type_traits>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "kotlin/ast.hpp"

namespace kotlin_destructuring {

inline void run(const auto& language) {
  namespace a = kotlin::ast;
  using Kind = a::DestructuringKind;
  struct Entry {
    std::string_view name, type, valOrVar, source;
    unsigned annotations = 0;
  };

  auto owned = [&](const cursiv::ParseResult& result) {
    if (!result.value) return false;
    bool valid = true;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        valid = false;
        return;
      }
      language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            valid &= child.parent == &node &&
                     result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *result.value);
    return valid && seen.size() == result.nodes().size();
  };
  auto verify = [&]<class Owner>(std::string_view source, Kind kind,
                                 std::initializer_list<Entry> entries,
                                 bool isVar = false,
                                 std::string_view loopPrefix = {}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, source, source);
    const Owner* owner = nullptr;
    unsigned owners = 0;
    for (const auto* node : result.nodes())
      if (const auto* value = cursiv::ast_cast<Owner>(node);
          value && value->destructuring == kind) {
        owner = value;
        ++owners;
      }
    CHECK(owners == 1);
    CHECK(owner && owner->declarators.size() == entries.size());
    if constexpr (std::is_same_v<Owner, a::PropertyDecl>)
      CHECK(owner && owner->isVar == isVar);
    if constexpr (std::is_same_v<Owner, a::ForExpr>)
      CHECK(owner && owner->valOrVar == loopPrefix);
    if (owner && owner->declarators.size() == entries.size()) {
      unsigned i = 0;
      for (const auto& expected : entries) {
        const auto* entry = owner->declarators[i++];
        CHECK(entry != nullptr);
        if (!entry) continue;
        const auto* type = cursiv::ast_cast<a::UserType>(entry->type);
        CHECK(entry->parent == owner);
        CHECK(entry->name == expected.name);
        CHECK(entry->valOrVar == expected.valOrVar);
        CHECK(entry->sourceName == expected.source);
        CHECK(entry->modifiers.empty());
        CHECK(entry->annotations.size() == expected.annotations);
        if (expected.type.empty()) {
          CHECK(!entry->type);
        } else {
          CHECK(type && type->segments.size() == 1 &&
                type->segments[0]->name == expected.type);
          CHECK(type && type->parent == entry);
        }
        for (const auto* annotation : entry->annotations) {
          CHECK(annotation && annotation->name == "A");
          CHECK(annotation && annotation->parent == entry);
        }
      }
    }
    CHECK(owned(result));
  };
  verify.template operator()<a::PropertyDecl>(
      "fun f(){ val (a: Int = aa, b,) = source }", Kind::named,
      {{"a", "Int", "", "aa"}, {"b", "", "", ""}});
  verify.template operator()<a::PropertyDecl>(
      "fun f(){ var [a: Int, b,] = source }", Kind::positional,
      {{"a", "Int", "", ""}, {"b", "", "", ""}}, true);
  verify.template operator()<a::PropertyDecl>(
      "fun f(){ (val a: Int = aa, var b,) = source }", Kind::named,
      {{"a", "Int", "val", "aa"}, {"b", "", "var", ""}});
  verify.template operator()<a::PropertyDecl>(
      "fun f(){ [val a: Int, var b,] = source }", Kind::positional,
      {{"a", "Int", "val", ""}, {"b", "", "var", ""}});
  verify.template operator()<a::PropertyDecl>(
      "fun f(){ val (@A a: Int = aa, b) = source }", Kind::named,
      {{"a", "Int", "", "aa", 1}, {"b", "", "", ""}});
  verify.template operator()<a::LambdaParam>(
      "fun f(){ val lambda = { (a: Int = aa, b,) -> a } }", Kind::named,
      {{"a", "Int", "", "aa"}, {"b", "", "", ""}});
  verify.template operator()<a::LambdaParam>(
      "fun f(){ val lambda = { [a: Int, b,] -> a } }", Kind::positional,
      {{"a", "Int", "", ""}, {"b", "", "", ""}});
  verify.template operator()<a::LambdaParam>(
      "fun f(){ val lambda = { (val a: Int = aa, val b,) -> a } }", Kind::named,
      {{"a", "Int", "val", "aa"}, {"b", "", "val", ""}});
  verify.template operator()<a::LambdaParam>(
      "fun f(){ val lambda = { [val a: Int, val b,] -> a } }", Kind::positional,
      {{"a", "Int", "val", ""}, {"b", "", "val", ""}});
  verify.template operator()<a::ForExpr>(
      "fun f(){ for ((a: Int = aa, b,) in items) {} }", Kind::named,
      {{"a", "Int", "", "aa"}, {"b", "", "", ""}});
  verify.template operator()<a::ForExpr>(
      "fun f(){ for ([a: Int, b,] in items) {} }", Kind::positional,
      {{"a", "Int", "", ""}, {"b", "", "", ""}});
  verify.template operator()<a::ForExpr>(
      "fun f(){ for ((val a: Int = aa, val b,) in items) {} }", Kind::named,
      {{"a", "Int", "val", "aa"}, {"b", "", "val", ""}});
  verify.template operator()<a::ForExpr>(
      "fun f(){ for ([val a: Int, val b,] in items) {} }", Kind::positional,
      {{"a", "Int", "val", ""}, {"b", "", "val", ""}});
  verify.template operator()<a::PropertyDecl>(
      "fun f(){ val a: Int = 1 }", Kind::none, {{"a", "Int", "", ""}});
  verify.template operator()<a::ForExpr>(
      "fun f(){ for (val a: Int in items) {} }", Kind::none,
      {{"a", "Int", "", ""}}, false, "val");
  verify.template operator()<a::PropertyDecl>(
      "fun f(){ val (a,b) = source }", Kind::named,
      {{"a", "", "", ""}, {"b", "", "", ""}});
  for (const std::string_view source :
       {"fun f(){ val [a = aa, b] = source }",
        "fun f(){ [val a = aa, val b] = source }",
        "fun f(){ (val a,b) = source }", "fun f(){ val (val a,b) = source }",
        "fun f(){ val [val a,b] = source }",
        "fun f(){ val lambda = { (var a,var b) -> a } }",
        "fun f(){ val lambda = { (val a,var b) -> a } }",
        "fun f(){ val lambda = { [val a,b] -> a } }",
        "fun f(){ for ((var a,var b) in items) {} }",
        "fun f(){ for ([val a,var b] in items) {} }",
        "fun f(){ for ([a = aa,b] in items) {} }", "fun f(){ val () = source }",
        "fun f(){ val [] = source }",
        "fun f(){ val (a = member.x,b) = source }",
        "fun f(){ val (a = 1,b) = source }"}) {
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

}  // namespace kotlin_destructuring
