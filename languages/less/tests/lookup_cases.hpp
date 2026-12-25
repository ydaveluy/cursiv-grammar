#pragma once
#include <string>
#include <string_view>
#include <unordered_set>
#include <variant>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "less/CoreServices.hpp"
#include "less/ast.hpp"

namespace less_lookup_cases {
namespace a = less::ast;
inline std::string name(const a::Name* value) {
  std::string out;
  if (value)
    for (const auto& part : value->parts) {
      if (const auto* text = std::get_if<std::string_view>(&part))
        out += *text;
      else
        out += "?";
    }
  return out;
}
inline std::string variable(const a::VariableName* value) {
  if (!value) return {};
  return value->inner ? "@@" + std::string(value->inner->name)
                      : "@" + std::string(value->name);
}
inline const a::Expr* atom(const a::CommandStatement* value) {
  if (!value || value->terms.size() != 1) return nullptr;
  const auto* add = value->terms[0];
  const auto* mul = add ? add->operand : nullptr;
  if (!mul || mul->terms.size() != 1) return nullptr;
  const auto* term = mul->terms[0];
  return term && term->items.size() == 1 ? term->items[0] : nullptr;
}
inline void run(const less::LessCoreServices& services) {
  struct Case {
    const char* name;
    const char* source;
    bool parses;
    std::size_t namespaces, calls, lookupCount;
    const char* lookups;
    const char* variable;
    bool hasArguments;
    std::size_t elements, args;
    const char* selector;
  };
  const Case cases[] = {
      {"mixin-call-lookup", "a{x:.m()[@c];}", true, 1, 1, 1, "@c", "", true, 1,
       0, ".m"},
      {"mixin-bare-lookup", "a{x:.m[@c];}", true, 1, 1, 1, "@c", "", false, 1,
       0, ".m"},
      {"mixin-id-child-path", "a{x:#ns > .m(1)[@c];}", true, 1, 1, 1, "@c", "",
       true, 2, 1, "#ns>.m"},
      {"lookup-chain", "a{x:.m()[@a][$b][];}", true, 1, 1, 3, "@a|$b|", "",
       true, 1, 0, ".m"},
      {"lookup-empty", "a{x:.m()[];}", true, 1, 1, 1, "", "", true, 1, 0, ".m"},
      {"lookup-numeric", "a{x:.m()[123];}", true, 1, 1, 1, "123", "", true, 1,
       0, ".m"},
      {"lookup-property-indirect", "a{x:.m()[$@key];}", true, 1, 1, 1, "$@key",
       "", true, 1, 0, ".m"},
      {"lookup-prefix-at-dollar", "a{x:.m()[@$key];}", true, 1, 1, 1, "@$key",
       "", true, 1, 0, ".m"},
      {"lookup-variable-indirect", "a{x:.m()[@@key];}", true, 1, 1, 1, "@@key",
       "", true, 1, 0, ".m"},
      {"variable-lookup", "a{x:@r[@c];}", true, 1, 0, 1, "@c", "@r", false, 0,
       0, ""},
      {"variable-indirect-lookup", "a{x:@@r[@c];}", true, 1, 0, 1, "@c", "@@r",
       false, 0, 0, ""},
      {"variable-call-value", "a{x:@r();}", false, 0, 0, 0, "", "", false, 0, 0,
       ""},
      {"variable-call-then-lookup", "a{x:@r()[@c];}", false, 0, 0, 0, "", "",
       false, 0, 0, ""},
      {"variable-gap-before-lookup", "a{x:@r [@c];}", false, 0, 0, 0, "", "",
       false, 0, 0, ""},
      {"mixin-gap-before-lookup", "a{x:.m() [@c];}", true, 1, 1, 1, "@c", "",
       true, 1, 0, ".m"},
      {"lookup-padding", "a{x:.m()[ @c ];}", true, 1, 1, 1, "@c", "", true, 1,
       0, ".m"},
      {"lookup-internal-name-space", "a{x:.m()[@ c];}", false, 0, 0, 0, "", "",
       false, 0, 0, ""},
      {"lookup-quoted", "a{x:.m()[\"c\"];}", false, 0, 0, 0, "", "", false, 0,
       0, ""},
      {"lookup-three-prefixes", "a{x:.m()[@@@c];}", false, 0, 0, 0, "", "",
       false, 0, 0, ""},
      {"bare-value-control", "a{x:.m;}", false, 0, 0, 0, "", "", false, 0, 0,
       ""},
      {"mixin-call-value", "a{x:.m();}", true, 0, 1, 0, "", "", true, 1, 0,
       ".m"},
      {"mixin-comma-arguments", "a{x:.m(1,2)[@c];}", true, 1, 1, 1, "@c", "",
       true, 1, 2, ".m"},
      {"mixin-named-semicolon-arguments", "a{x:.m(@x:1;@y:2)[@c];}", true, 1, 1,
       1, "@c", "", true, 1, 2, ".m"},
      {"lookup-in-function-argument", "a{x:f(.m()[@c],1);}", true, 1, 1, 1,
       "@c", "", true, 1, 0, ".m"},
      {"mixin-escaped-name", "a{x:.m\\69 x()[@c];}", true, 1, 1, 1, "@c", "",
       true, 1, 0, ".m\\69 x"},
      {"hex-id-bare-lookup", "a{x:#abc[@c];}", true, 1, 1, 1, "@c", "", false,
       1, 0, "#abc"},
      {"hex-id-paren-lookup", "a{x:#abc()[@c];}", false, 0, 0, 0, "", "", false,
       0, 0, ""},
      {"short-id-paren-lookup", "a{x:#ab()[@c];}", true, 1, 1, 1, "@c", "",
       true, 1, 0, "#ab"},
      {"five-hex-bare-lookup", "a{x:#abcde[@c];}", true, 1, 1, 1, "@c", "",
       false, 1, 0, "#abcde"},
      {"five-hex-paren-lookup", "a{x:#abcde()[@c];}", true, 1, 1, 1, "@c", "",
       true, 1, 0, "#abcde"},
      {"six-hex-bare-lookup", "a{x:#abcdef[@c];}", true, 1, 1, 1, "@c", "",
       false, 1, 0, "#abcdef"},
      {"six-hex-paren-lookup", "a{x:#abcdef()[@c];}", false, 0, 0, 0, "", "",
       false, 0, 0, ""},
      {"hex-color-control", "a{x:#abc;}", true, 0, 0, 0, "", "", false, 0, 0,
       ""},
  };
  for (const auto& test : cases) {
    const auto parsed = services.parser->parse(test.source, cursiv::kNoCancel);
    const bool clean = parsed.accepted && !parsed.cst().recovered() &&
                       parsed.diagnostics.empty() && parsed.value;
    CHECK(clean == test.parses);

    if (!clean) continue;
    CHECK(parsed.cst().text() == test.source);
    std::vector<const a::NamespaceValue*> namespaces;
    std::vector<const a::MixinRef*> calls;
    for (const auto* node : parsed.nodes()) {
      if (const auto* value = cursiv::ast_cast<a::NamespaceValue>(node))
        namespaces.push_back(value);
      if (const auto* value = cursiv::ast_cast<a::MixinRef>(node))
        calls.push_back(value);
    }
    CHECK(namespaces.size() == test.namespaces && calls.size() == test.calls);
    if (namespaces.size() == 1) {
      const auto* ns = namespaces[0];
      std::string keys;
      for (std::size_t i = 0; i < ns->lookups.size(); ++i) {
        if (i) keys += '|';
        keys += ns->lookups[i];
      }
      CHECK(ns->lookups.size() == test.lookupCount && keys == test.lookups);
      CHECK(bool(ns->call) != bool(ns->variable));
      if (ns->variable) {
        CHECK(ns->variable->parent == ns &&
              variable(ns->variable) == test.variable);
      } else
        CHECK(ns->call && ns->call->parent == ns && test.variable[0] == '\0');
    }
    if (calls.size() == 1) {
      const auto* call = calls[0];
      const auto* target = call->target;
      CHECK(target && target->parent == call &&
            target->elements.size() == test.elements &&
            call->hasArguments == test.hasArguments && !call->important);
      std::string selector;
      if (target) {
        for (const auto* element : target->elements) {
          CHECK(element && element->parent == target && !element->descendant);
          if (!element) continue;
          if (element->prefix) {
            CHECK(*element->prefix == a::SelectorPrefix::child);
            selector += '>';
          }
          if (const auto* named = cursiv::ast_cast<a::NamedElement>(element))
            selector += name(named->name);
          else if (const auto* id = cursiv::ast_cast<a::IdElement>(element))
            selector += "#" + name(id->name);
          else
            CHECK(!"native mixin target contains only class/id elements");
        }
      }
      CHECK(selector == test.selector);
      std::size_t args = call->args.size();
      for (const auto* group : call->argumentGroups)
        if (group) args += group->items.size();
      CHECK(args == test.args);
      const std::string_view testName(test.name);
      if (testName == "mixin-comma-arguments" ||
          testName == "mixin-id-child-path") {
        CHECK(call->argumentGroups.empty() && call->args.size() == test.args);
        for (std::size_t i = 0; i < call->args.size(); ++i) {
          const auto* number =
              cursiv::ast_cast<a::Measurement>(atom(call->args[i]));
          CHECK(number && number->value == i + 1);
        }
      }
      if (testName == "mixin-named-semicolon-arguments") {
        CHECK(call->args.empty() && call->argumentGroups.size() == 2);
        for (std::size_t i = 0; i < call->argumentGroups.size(); ++i) {
          const auto* group = call->argumentGroups[i];
          const auto* named =
              group && group->items.size() == 1
                  ? cursiv::ast_cast<a::NamedArgument>(atom(group->items[0]))
                  : nullptr;
          const auto* value =
              named && named->value && named->value->items.size() == 1
                  ? cursiv::ast_cast<a::Measurement>(
                        atom(named->value->items[0]))
                  : nullptr;
          CHECK(named && variable(named->name) == (i == 0 ? "@x" : "@y") &&
                value && value->value == i + 1);
        }
      }
      if (!test.namespaces)
        CHECK(cursiv::ast_cast<a::MulTerm>(call->parent) != nullptr);
    }
    if (std::string_view(test.name) == "hex-color-control") {
      bool color = false;
      for (const auto* node : parsed.nodes())
        if (const auto* value = cursiv::ast_cast<a::ColorLit>(node))
          color |= value->value == "#abc";
      CHECK(color);
    }
    std::unordered_set<const cursiv::AstNode*> seen;
    std::vector<const cursiv::AstNode*> work = {parsed.value};
    while (!work.empty()) {
      const auto* node = work.back();
      work.pop_back();
      if (!seen.insert(node).second) {
        CHECK(!"unique AST owner");
        continue;
      }
      services.astReflection->visitProperties(*node, [&](auto, auto,
                                                         const auto& child) {
        CHECK(child.parent == node && node->cstNodeId < parsed.cst().size() &&
              child.cstNodeId < parsed.cst().size() &&
              parsed.cst().contains(node->cstNodeId, child.cstNodeId));
        work.push_back(&child);
      });
    }
    CHECK(seen.size() == parsed.nodes().size() && !parsed.value->parent);
  }
  // Existing statement-call API keeps its separator/important ownership;
  // these are primary-backed regressions, not extra fresh native witnesses.
  for (const auto* source : {"a{.m(1);}", "a{.m(1)!important;}"}) {
    const auto r =
        cursiv::test::expectCleanParse(*services.parser, source, source);

    bool found = false;
    for (const auto* node : r.nodes()) {
      if (const auto* call = cursiv::ast_cast<a::MixinRef>(node))
        found |=
            call->hasArguments &&
            call->important == (std::string_view(source).find("important") !=
                                std::string_view::npos) &&
            cursiv::ast_cast<a::Block>(call->parent);
    }
    CHECK(found);
  }
}
}  // namespace less_lookup_cases
