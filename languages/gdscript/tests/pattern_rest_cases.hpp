#pragma once

#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "gdscript/ast.hpp"

namespace gdscript_pattern_rest {

inline void run(const auto& language) {
  namespace a = gdscript::ast;

  auto source = [](std::string_view pattern) {
    return "func f(value):\n    match value:\n        " + std::string(pattern) +
           ":\n            pass\n";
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
  auto verify = [&]<class Pattern>(std::string_view pattern, unsigned count,
                                   bool rest, bool binding = true) {
    const auto text = source(pattern);
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, text, pattern);
    CHECK(owned(result));
    const a::MatchCase* branch = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* matchCase = cursiv::ast_cast<a::MatchCase>(node))
        branch = matchCase;
    const auto* value = branch && branch->patterns.size() == 1
                            ? cursiv::ast_cast<Pattern>(branch->patterns[0])
                            : nullptr;
    REQUIRE(value != nullptr);
    CHECK(value->openEnded == rest);
    REQUIRE(value->items.size() == count);
    if (count == 0) return;
    const a::BindingPattern* entry = nullptr;
    if constexpr (std::is_same_v<Pattern, a::ArrayPattern>)
      entry = cursiv::ast_cast<a::BindingPattern>(value->items[0]);
    else {
      const auto* item = value->items[0];
      REQUIRE(item != nullptr);
      const auto* key = cursiv::ast_cast<a::StringLit>(item->key);
      CHECK(key && key->text == "\"key\"");
      entry = cursiv::ast_cast<a::BindingPattern>(item->value);
      if (!binding) CHECK(!item->value);
    }
    if (binding) CHECK(entry && entry->name == "head");
  };
  verify.template operator()<a::ArrayPattern>("[]", 0, false);
  verify.template operator()<a::ArrayPattern>("[..]", 0, true);
  verify.template operator()<a::ArrayPattern>("[. .]", 0, true);
  verify.template operator()<a::ArrayPattern>("[..,]", 0, true);
  verify.template operator()<a::ArrayPattern>("[var head]", 1, false);
  verify.template operator()<a::ArrayPattern>("[var head,]", 1, false);
  verify.template operator()<a::ArrayPattern>("[var head, ..]", 1, true);
  verify.template operator()<a::ArrayPattern>("[var head, ..,]", 1, true);
  verify.template operator()<a::DictPattern>("{}", 0, false);
  verify.template operator()<a::DictPattern>("{..}", 0, true);
  verify.template operator()<a::DictPattern>("{. .}", 0, true);
  verify.template operator()<a::DictPattern>("{..,}", 0, true);
  verify.template operator()<a::DictPattern>("{\"key\": var head,}", 1, false);
  verify.template operator()<a::DictPattern>("{\"key\": var head, ..}", 1,
                                             true);
  verify.template operator()<a::DictPattern>("{\"key\": var head, ..,}", 1,
                                             true);
  verify.template operator()<a::DictPattern>("{\"key\", ..}", 1, true, false);
  for (const std::string_view pattern :
       {"[var head ..]", "[_ ..]", "[var head . .]", "[a, b..]",
        "{\"key\": var head ..}", "{\"key\" ..}", "{\"key\": value ..}",
        "[.., var head]", "{.., \"key\": var head}", "[.., ..]", "{.., ..}",
        "[,]", "{,}", "[.]", "{.}"}) {
    const auto text = source(pattern);
    const auto result = language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

}  // namespace gdscript_pattern_rest
