#pragma once

#include <initializer_list>
#include <string_view>
#include <unordered_set>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "less/CoreServices.hpp"
#include "less/ast.hpp"

namespace less_detached_arguments {
namespace a = less::ast;

inline const a::Expr* atom(const a::CommandStatement* command) {
  if (!command || command->terms.size() != 1 || !command->terms[0] ||
      command->terms[0]->op || !command->terms[0]->operand)
    return nullptr;
  const auto* mul = command->terms[0]->operand;
  if (mul->terms.size() != 1 || !mul->terms[0] || mul->terms[0]->op ||
      mul->terms[0]->items.size() != 1)
    return nullptr;
  return mul->terms[0]->items[0];
}

inline void run(const less::LessCoreServices& language) {
  struct Case {
    const char *name, *source;
    unsigned detached, named;
  };
  const Case cases[] = {
      {"basic", ".m(@r){@r();}a{.m({color:red;});}", 1, 0},
      {"two-comma", ".m(@a,@b){@a();@b();}a{.m({x:1;},{y:2;});}", 2, 0},
      {"block-then-value", ".m(@r,@n){@r();n:@n;}a{.m({x:1;},2);}", 1, 0},
      {"value-then-block", ".m(@n,@r){@r();n:@n;}a{.m(2,{x:1;});}", 1, 0},
      {"semicolon", ".m(@r;@n){@r();n:@n;}a{.m({x:1;};2);}", 1, 0},
      {"comma-list-semicolon",
       ".m(@vals;@r){list:@vals;@r();}a{.m(1,2;{x:1;});}", 1, 0},
      {"named-comma", ".m(@r;@n:0){@r();n:@n;}a{.m(@n:2,@r:{x:1;});}", 1, 2},
      {"named-semicolon", ".m(@r;@n:0){@r();n:@n;}a{.m(@r:{x:1;};@n:2);}", 1,
       2},
      {"named-list",
       ".m(@vals;@r){list:@vals;@r();}a{.m(@vals:1,2;@r:{x:1;});}", 1, 2},
      {"hash-path", "a{#ns>.m(@r:{x:1;});}", 1, 1},
      {"class-path", "a{.ns .m(@r:{x:1;});}", 1, 1},
      {"default-comma", ".m(@r:{x:1;},@n:2){@r();n:@n;}a{.m();}", 1, 0},
      {"default-semicolon", ".m(@r:{x:1;};@n:2){@r();n:@n;}a{.m();}", 1, 0},
      {"function", "a{x:foo({color:red;});}", 1, 0},
      {"function-semicolon", "a{x:foo(1,2;{color:red;});}", 1, 0},
      {"empty", ".m(@r){@r();}a{.m({});}", 1, 0},
      {"nested", ".m(@r){@r();}a{.m({b{color:red;}@v:1;x:@v;});}", 1, 0},
      {"comment", ".m(@r){@r();}a{.m(/*arg*/{x:1;});}", 1, 0},
      {"existing-variable", "@dr:{x:1;};a{@dr();}", 0, 0},
      {"default-list", ".m(@r:{x:1;},2;@n:0){}a{.m();}", 1, 0},
  };
  for (const auto& test : cases) {
    const auto result = cursiv::test::expectCleanParse(*language.parser,
                                                       test.source, test.name);

    CHECK(result.cst().text() == test.source);
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        CHECK(!"duplicate AST edge");
        return;
      }
      CHECK(node.cstNodeId < result.cst().size());
      language.astReflection->visitProperties(
          node, [&](auto, auto, auto& child) {
            CHECK(child.parent == &node);
            CHECK(node.cstNodeId < result.cst().size() &&
                  child.cstNodeId < result.cst().size() &&
                  result.cst().contains(node.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    if (result.value) {
      CHECK(result.value->parent == nullptr);
      walk(walk, *result.value);
    }
    CHECK(seen.size() == result.nodes().size());
    unsigned detached = 0, named = 0;
    const a::DetachedRuleset* block = nullptr;
    const a::MixinRef* call = nullptr;
    const a::FuncCall* function = nullptr;
    const a::MixinDef* definition = nullptr;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<a::DetachedRuleset>(node)) {
        ++detached;
        block = value;
        CHECK(value->body && value->body->parent == value);
      }
      if (const auto* value = cursiv::ast_cast<a::NamedArgument>(node)) {
        ++named;
        CHECK(value->name && value->value && !value->value->items.empty() &&
              value->name->parent == value && value->value->parent == value);
      }
      if (const auto* value = cursiv::ast_cast<a::MixinRef>(node)) call = value;
      if (const auto* value = cursiv::ast_cast<a::FuncCall>(node))
        function = value;
      if (const auto* value = cursiv::ast_cast<a::MixinDef>(node))
        definition = value;
    }
    CHECK(detached == test.detached && named == test.named);
    const std::string_view name{test.name};
    if (name == "basic") {
      const auto* property =
          block && block->body && block->body->items.size() == 1
              ? std::get_if<a::Property*>(&block->body->items[0])
              : nullptr;
      const auto* red = property && *property && (*property)->value &&
                                (*property)->value->items.size() == 1
                            ? cursiv::ast_cast<a::IdentValue>(
                                  atom((*property)->value->items[0]))
                            : nullptr;
      CHECK(call && call->args.size() == 1 && call->argumentGroups.empty() &&
            atom(call->args[0]) == block && red && red->name &&
            red->name->parts.size() == 1 &&
            std::holds_alternative<std::string_view>(red->name->parts[0]) &&
            std::get<std::string_view>(red->name->parts[0]) == "red");
    }
    if (name == "semicolon" || name == "comma-list-semicolon" ||
        name == "named-semicolon" || name == "named-list") {
      CHECK(call && call->args.empty() && call->argumentGroups.size() == 2);
      if (call && call->argumentGroups.size() == 2 && call->argumentGroups[0] &&
          call->argumentGroups[1] && name == "comma-list-semicolon") {
        CHECK(call->argumentGroups[0]->items.size() == 2 &&
              call->argumentGroups[1]->items.size() == 1 &&
              atom(call->argumentGroups[1]->items[0]) == block);
      }
      if (call && call->argumentGroups.size() == 2 && call->argumentGroups[0] &&
          call->argumentGroups[1] && name == "named-list") {
        const auto* values = call->argumentGroups[0]->items.size() == 1
                                 ? cursiv::ast_cast<a::NamedArgument>(
                                       atom(call->argumentGroups[0]->items[0]))
                                 : nullptr;
        const auto* rules = call->argumentGroups[1]->items.size() == 1
                                ? cursiv::ast_cast<a::NamedArgument>(
                                      atom(call->argumentGroups[1]->items[0]))
                                : nullptr;
        CHECK(values && values->name && values->value &&
              values->name->name == "vals" &&
              values->value->items.size() == 2 && rules && rules->name &&
              rules->value && rules->name->name == "r" &&
              rules->value->items.size() == 1 &&
              atom(rules->value->items[0]) == block);
      }
    }
    if (name == "named-comma") {
      const auto* first =
          call && call->args.size() == 2
              ? cursiv::ast_cast<a::NamedArgument>(atom(call->args[0]))
              : nullptr;
      const auto* second =
          call && call->args.size() == 2
              ? cursiv::ast_cast<a::NamedArgument>(atom(call->args[1]))
              : nullptr;
      CHECK(call && call->argumentGroups.empty() && first && first->name &&
            first->name->name == "n" && second && second->name &&
            second->value && second->name->name == "r" &&
            second->value->items.size() == 1 &&
            atom(second->value->items[0]) == block);
    }
    if (name.starts_with("default")) {
      const auto* first =
          definition && !definition->params.empty()
              ? std::get_if<a::VariableDecl*>(&definition->params[0])
              : nullptr;
      CHECK(first && *first && (*first)->value &&
            (*first)->value->items.size() ==
                (name == "default-list" ? 2u : 1u) &&
            atom((*first)->value->items[0]) == block);
    }
    if (name == "function") {
      CHECK(function && function->args.size() == 1 &&
            function->argumentGroups.empty() &&
            atom(function->args[0]) == block);
    }
    if (name == "function-semicolon") {
      CHECK(function && function->args.empty() &&
            function->argumentGroups.size() == 2 &&
            function->argumentGroups[0] && function->argumentGroups[1] &&
            function->argumentGroups[0]->items.size() == 2 &&
            function->argumentGroups[1]->items.size() == 1 &&
            atom(function->argumentGroups[1]->items[0]) == block);
    }
    if (name == "empty")
      CHECK(block && block->body && block->body->items.empty());
    if (name == "nested")
      CHECK(block && block->body && block->body->items.size() == 3);
  }
  // Less4.6.3 consumes and discards the expression after the block in these
  // two forms. This port's documented profile requires an explicit separator.
  for (const auto* source : {"a{.m({x:1;} 2);}", "a{.m({x:1;} +2);}"}) {
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto* source : {"a{x:{color:red;};}", "a{.m(@r:);}",
                             "a{.m(1,@x:2;3);}", "a{.m(@x:1,@y:2;3);}",
                             "a{x:foo(@r:{x:1;});}", "a{.m:foo(@r:{x:1;});}"}) {
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace less_detached_arguments
