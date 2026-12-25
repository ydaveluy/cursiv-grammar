#pragma once

#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "llvmir/ast.hpp"

namespace llvm_attribute_groups {

inline void run(const auto& language) {
  namespace a = llvmir::ast;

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
  constexpr std::string_view combined =
      "declare void @f() #0\n"
      "attributes #0 = { align = 8 alignstack = 16 \"target-cpu\"=\"x86-64\" "
      "nounwind }\n";
  {
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, combined);
    const auto* module = cursiv::ast_cast<a::Module>(result.value);
    const auto* function =
        module && module->entities.size() == 2
            ? cursiv::ast_cast<a::FuncDecl>(module->entities[0])
            : nullptr;
    const auto* group =
        module && module->entities.size() == 2
            ? cursiv::ast_cast<a::AttrGroupDef>(module->entities[1])
            : nullptr;
    CHECK(function && function->header &&
          function->header->fields.size() == 1 &&
          function->header->fields[0]->name == "#0");
    REQUIRE(group);
    CHECK(group->id == "#0");
    REQUIRE(group->attrs.size() == 4);
    const auto* align = group->attrs[0];
    const auto* stack = group->attrs[1];
    const auto* pair = group->attrs[2];
    const auto* bare = group->attrs[3];
    REQUIRE(align);
    REQUIRE(stack);
    REQUIRE(pair);
    REQUIRE(bare);
    CHECK(align->name == "align");
    CHECK(align->intArg && *align->intArg == "8");
    CHECK(stack->name == "alignstack");
    CHECK(stack->intArg && *stack->intArg == "16");
    CHECK(pair->name == "\"target-cpu\"");
    CHECK(pair->stringArg && *pair->stringArg == "\"x86-64\"");
    CHECK(bare->name == "nounwind");
    CHECK(owned(result));
  }
  for (const std::string_view source :
       {"attributes #0 = { nounwind }\n", "attributes #0 = { align = 8 }\n",
        "attributes #0 = { alignstack = 16 }\n",
        "declare void @f() align 8\n"}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, source, source);
    bool attr = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<a::Attr>(node))
        attr |= value->name == "nounwind" ||
                (value->name == "align" && value->intArg &&
                 *value->intArg == "8") ||
                (value->name == "alignstack" && value->intArg &&
                 *value->intArg == "16");
    }
    CHECK(attr && owned(result));
  }
  for (const std::string_view source :
       {"attributes #0 = {}\n", "attributes #0 = { #0 }\n",
        "attributes #0 = { #1 }\nattributes #1 = { nounwind }\n",
        "attributes #0 = { align 8 }\n", "attributes #0 = { align(8) }\n",
        "attributes #0 = { alignstack(16) }\n",
        "attributes #0 = { nounwind, noinline }\n",
        "attributes #0 = { align = }\n"}) {
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

}  // namespace llvm_attribute_groups
