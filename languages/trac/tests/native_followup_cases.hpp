#pragma once
#include <string_view>
#include <unordered_set>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "trac/ast.hpp"
namespace trac_native_followup {
template <class Language>
void run(const Language& language) {
  namespace a = trac::ast;
  const auto r = cursiv::test::expectCleanParse(
      *language.language.parser, "#(ps,(#(rs)),#(rs),two words)");
  const auto* root = r.template valueAs<a::Program>();

  REQUIRE(root);
  REQUIRE(root->macros.size() == 1);
  const auto* active = cursiv::ast_cast<a::Active>(root->macros[0]);
  REQUIRE(active);
  CHECK(active->name == "ps");
  REQUIRE(active->args.size() == 3);
  REQUIRE(active->args[0]->quoted);
  REQUIRE(!active->args[1]->quoted);
  REQUIRE(!active->args[2]->quoted);
  for (int i = 0; i < 2; ++i) {
    const auto* p = std::get_if<a::Macro*>(&active->args[i]->value);
    const auto* nested = p ? cursiv::ast_cast<a::Active>(*p) : nullptr;
    REQUIRE(nested);
    CHECK(nested->name == "rs");
    CHECK(nested->parent == active->args[i]);
  }
  const auto* text = std::get_if<std::string_view>(&active->args[2]->value);
  REQUIRE(text);
  CHECK(*text == "two words");
  std::unordered_set<const cursiv::AstNode*> seen;
  bool owned = true;
  auto walk = [&](auto&& self, const cursiv::AstNode& node) {
    if (!seen.insert(&node).second) {
      owned = false;
      return;
    }
    language.language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          owned &= child.parent == &node &&
                   r.cst().contains(node.cstNodeId, child.cstNodeId);
          self(self, child);
        });
  };
  walk(walk, *root);
  CHECK(owned && seen.size() == r.nodes().size());
}
}  // namespace trac_native_followup
