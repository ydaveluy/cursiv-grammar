#pragma once

#include <string>
#include <unordered_set>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "stellaris/CoreServices.hpp"
#include "stellaris/ast.hpp"

namespace parameter_regressions {
inline void run(const stellaris::StellarisCoreServices& services,
                const stellaris::StellarisSharedCoreServices& shared) {
  namespace ast = stellaris::ast;
  struct Case {
    const char* source;
    const char* name;
    bool undefined;
    const char* scalar;  // null means an object body
    std::size_t parameters;
    std::size_t items;
  };
  const Case cases[] = {
      {"generate_advisor = { [[effect] $effect$ ] }", "effect", false,
       "$effect$", 1, 0},
      {"generate_advisor = { [[scaled_skill] a=b ] }", "scaled_skill", false,
       nullptr, 1, 1},
      {"generate_advisor = { [[add] if = { a=b }] }", "add", false, nullptr, 1,
       1},
      {"generate_advisor = { [[add] if={a=b}] [[remove] if={c=d}] }", "add",
       false, nullptr, 2, 1},
      {"generate_advisor = { [[!scaled_skill] a=b ] }", "scaled_skill", true,
       nullptr, 1, 1},
      {"[[p] value]", "p", false, "value", 1, 0},
      {"[[!p] value]", "p", true, "value", 1, 0},
      {"x={a=b [[p] value] c=d}", "p", false, "value", 1, 0},
      {"x={[[p] a=b c=d]}", "p", false, nullptr, 1, 2},
      {"x={[[p] a=b [[q] nested]]}", "p", false, nullptr, 2, 2},
      {"[[\"p\"] \"raw\"]", "\"p\"", false, "\"raw\"", 1, 0},
      {"[[=] value]", "=", false, "value", 1, 0},
      {"[[ ] value]", " ", false, "value", 1, 0},
      {"[[!!] value]", "!", true, "value", 1, 0},
      {"x={[[p] #body\n value ;\n]}", "p", false, "value", 1, 0},
      {"x={[[p] first {a=b}]}", "p", false, nullptr, 1, 1},
  };
  for (const auto& test : cases) {
    const std::string source(test.source);
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, source);

    REQUIRE(cursiv::ast_cast<ast::Document>(result.value));
    std::vector<const ast::ParameterDefinition*> parameters;
    std::unordered_set<const cursiv::AstNode*> seen;
    bool parents = result.value->parent == nullptr;
    const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        parents = false;
        return;
      }
      if (const auto* parameter =
              cursiv::ast_cast<ast::ParameterDefinition>(&node))
        parameters.push_back(parameter);
      services.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            parents &= child.parent == &node &&
                       result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    visit(visit, *result.value);
    REQUIRE(parents);
    REQUIRE(seen.size() == result.nodes().size());
    REQUIRE(parameters.size() == test.parameters);
    CHECK(parameters[0]->name == test.name);
    CHECK(parameters[0]->undefined == test.undefined);
    REQUIRE(parameters[0]->value);
    if (test.scalar) {
      const auto* scalar = cursiv::ast_cast<ast::Scalar>(parameters[0]->value);
      REQUIRE(scalar);
      REQUIRE(!scalar->quoted);
      CHECK(scalar->text == test.scalar);
    } else {
      const auto* group = cursiv::ast_cast<ast::Group>(parameters[0]->value);
      REQUIRE(group);
      REQUIRE(group->closed);
      REQUIRE(!group->header);
      REQUIRE(group->items.size() == test.items);
      const auto* first = cursiv::ast_cast<ast::KeyValue>(group->items[0]);
      REQUIRE(first);
      REQUIRE(first->key);
      REQUIRE(!first->key->quoted);
      REQUIRE(first->value);
    }
    auto document = shared.documentFactory->fromString(
        source, "file:///parameters.stellaris", cursiv::kNoCancel);
    const auto diagnostics = services.documentValidator->validateDocument(
        *document, cursiv::kNoCancel);
    CHECK(diagnostics.empty());
  }
  for (const char* source :
       {"[[", "[name] value", "[[name value] x]", "[[ name] x]", "[[name ] x]",
        "[[name]", "[[!name]"}) {
    const auto result = services.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace parameter_regressions
