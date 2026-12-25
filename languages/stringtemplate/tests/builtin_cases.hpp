#pragma once

#include <string>
#include <string_view>
#include <unordered_set>

#include "builtin_inputs.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "stringtemplate/ast.hpp"

namespace stringtemplate_builtins {
inline std::string_view trim(std::string_view text) {
  const auto first = text.find_first_not_of(" \t\r\n");
  if (first == text.npos) return {};
  return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}
inline void run(const auto& services) {
  namespace ast = stringtemplate::ast;
  for (const auto& test : cases) {
    const auto v =
        cursiv::test::validationHelper(services, std::string(test.source));
    const auto& r = v.document->parseResult;
    const bool clean =
        r.accepted && !r.cst().recovered() && v.diagnostics.empty();
    CHECK(clean == test.valid);
    if (!clean) continue;
    const auto* root = r.template valueAs<ast::Template>();
    REQUIRE(root);
    CHECK(root->parent == v.document.get());
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;

    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;

        return;
      }
      services.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            const bool parent = child.parent == &node;
            const bool contains =
                node.cstNodeId < r.cst().size() &&
                child.cstNodeId < r.cst().size() &&
                r.cst().contains(node.cstNodeId, child.cstNodeId);

            owned &= parent && contains;
            self(self, child);
          });
    };
    walk(walk, *root);

    REQUIRE(owned);
    REQUIRE(seen.size() == r.nodes().size());
    const auto* tag = root->elements.size() == 1
                          ? cursiv::ast_cast<ast::ExprTag>(root->elements[0])
                          : nullptr;
    const auto* map =
        tag ? cursiv::ast_cast<ast::MapExpr>(tag->value) : nullptr;
    const auto* call = map && map->sources.size() == 1
                           ? cursiv::ast_cast<ast::CallExpr>(map->sources[0])
                           : nullptr;
    REQUIRE(call);
    const std::string_view id = test.id;
    const bool generic = id == "longer-name" || id == "case-sensitive" ||
                         id == "rooted-name" || id == "qualified-tail" ||
                         id == "qualified-head";
    const auto stem = id.substr(0, id.find('-'));
    const bool nativeName =
        stem == "first" || stem == "last" || stem == "rest" ||
        stem == "trunc" || stem == "strip" || stem == "trim" ||
        stem == "length" || stem == "strlen" || stem == "reverse";
    REQUIRE(generic || trim(call->name) ==
                           (nativeName ? stem : std::string_view("first")));
    if (id.ends_with("-empty")) {
      REQUIRE(!call->args);
      continue;
    }
    REQUIRE(call->args);
    REQUIRE(call->args->items.size() == (generic ? 2u : 1u));
    for (const auto* arg : call->args->items) {
      CHECK(arg->name.empty());
      REQUIRE(!arg->ellipsis);
      CHECK(arg->value);
    }
    if (generic) {
      const auto expected = id == "longer-name"      ? "firstx"
                            : id == "case-sensitive" ? "First"
                            : id == "rooted-name"    ? "/first"
                            : id == "qualified-tail" ? "ns/first"
                                                     : "first/t";
      CHECK(trim(call->name) == expected);
      continue;
    }
    const auto* operand =
        cursiv::ast_cast<ast::MapExpr>(call->args->items[0]->value);
    REQUIRE(operand);
    if (id == "zipped-operand" || id == "zipped-named-target") {
      const auto* x = operand->sources.size() == 2
                          ? cursiv::ast_cast<ast::NameExpr>(operand->sources[0])
                          : nullptr;
      const auto* y = operand->sources.size() == 2
                          ? cursiv::ast_cast<ast::NameExpr>(operand->sources[1])
                          : nullptr;
      REQUIRE(x);
      CHECK(x->name == "x");
      REQUIRE(y);
      CHECK(y->name == "y");
      REQUIRE(operand->stages.size() == 1);
      REQUIRE(operand->stages[0]->targets.size() == 1);
      if (id == "zipped-operand") {
        const auto* target = cursiv::ast_cast<ast::SubTemplateExpr>(
            operand->stages[0]->targets[0]);
        REQUIRE(target);
        REQUIRE(target->params.size() == 2);
        CHECK(target->params[0] == "a");
        CHECK(target->params[1] == "b");
        REQUIRE(target->body.size() == 2);
      }
    } else if (id == "nested-one") {
      const auto* nested =
          operand->sources.size() == 1
              ? cursiv::ast_cast<ast::CallExpr>(operand->sources[0])
              : nullptr;
      REQUIRE(nested);
      CHECK(trim(nested->name) == "last");
      REQUIRE(nested->args);
      REQUIRE(nested->args->items.size() == 1);
    } else if (id == "list-operand") {
      const auto* list =
          operand->sources.size() == 1
              ? cursiv::ast_cast<ast::ListExpr>(operand->sources[0])
              : nullptr;
      REQUIRE(list);
      REQUIRE(list->items.size() == 2);
    }
  }
}
}  // namespace stringtemplate_builtins
