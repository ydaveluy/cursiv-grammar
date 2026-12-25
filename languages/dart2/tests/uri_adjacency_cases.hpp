#pragma once

#include <initializer_list>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "dart2/ast.hpp"

namespace dart2_uri_adjacency {

inline void run(const auto& language) {
  namespace a = dart2::ast;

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
  auto strings = [](const a::StringValue* value,
                    std::initializer_list<std::string_view> expected,
                    bool rawFirst = false, bool multilineFirst = false) {
    std::vector<const a::StringLit*> parts;
    if (const auto* single = cursiv::ast_cast<a::StringLit>(value))
      parts.push_back(single);
    else if (const auto* adjacent = cursiv::ast_cast<a::AdjacentStrings>(value))
      for (const auto* part : adjacent->parts) parts.push_back(part);
    if (parts.size() != expected.size() ||
        (expected.size() == 1 && !cursiv::ast_cast<a::StringLit>(value)) ||
        (expected.size() > 1 && !cursiv::ast_cast<a::AdjacentStrings>(value)))
      return false;
    unsigned i = 0;
    for (const auto text : expected) {
      const auto* literal = parts[i];
      if (!literal || literal->raw != (i == 0 && rawFirst) ||
          literal->multiline != (i == 0 && multilineFirst))
        return false;
      std::string actual;
      for (const auto& part : literal->parts) {
        const auto* segment = std::get_if<std::string_view>(&part);
        if (!segment) return false;
        actual += *segment;
      }
      if (actual != text) return false;
      ++i;
    }
    return true;
  };
  struct Case {
    const char* name;
    std::string_view source;
  };
  constexpr Case positives[] = {
      {"import", "import 'a' '.dart';"},
      {"export", "export 'a' /*join*/ '.dart' show A;"},
      {"part", "part 'a' '.dart';"},
      {"partof", "part of 'a' '.dart';"},
      {"config",
       "import 'base.dart' if (dart.library.io == 'tr' 'ue') 'io' '.dart' as "
       "io;"},
      {"configs",
       "import 'a' '.dart' if(flag) 'b' '.dart' if(second == r'tr' 'ue') r'c' "
       "'.dart';"},
      {"multiline", "import '''a''' '.dart';"},
      {"single", "import 'single.dart';"},
      {"named", "part of a.b;"},
  };
  for (const auto& test : positives) {
    const auto result = cursiv::test::expectCleanParse(*language.parser,
                                                       test.source, test.name);
    CHECK(owned(result));
    const auto* unit = cursiv::ast_cast<a::CompilationUnit>(result.value);
    REQUIRE(unit);
    const std::string_view name = test.name;
    if (name == "export") {
      REQUIRE(unit->exports.size() == 1);
      CHECK(strings(unit->exports[0]->uri, {"a", ".dart"}));
      REQUIRE(unit->exports[0]->combinators.size() == 1);
      CHECK(!unit->exports[0]->combinators[0]->isHide);
      REQUIRE(unit->exports[0]->combinators[0]->names.size() == 1);
      CHECK(unit->exports[0]->combinators[0]->names[0] == "A");
    } else if (name == "part") {
      REQUIRE(unit->parts.size() == 1);
      CHECK(strings(unit->parts[0]->uri, {"a", ".dart"}));
    } else if (name == "partof") {
      REQUIRE(unit->partOf);
      CHECK(unit->partOf->nameParts.empty());
      CHECK(strings(unit->partOf->uri, {"a", ".dart"}));
    } else if (name == "named") {
      REQUIRE(unit->partOf);
      CHECK(!unit->partOf->uri);
      REQUIRE(unit->partOf->nameParts.size() == 2);
      CHECK(unit->partOf->nameParts[0] == "a");
      CHECK(unit->partOf->nameParts[1] == "b");
    } else {
      REQUIRE(unit->imports.size() == 1);
      const auto* directive = unit->imports[0];
      if (name == "single") {
        CHECK(strings(directive->uri, {"single.dart"}));
      } else if (name == "multiline") {
        CHECK(strings(directive->uri, {"a", ".dart"}, false, true));
      } else if (name == "config") {
        CHECK(strings(directive->uri, {"base.dart"}));
        CHECK(directive->asName == "io");
        REQUIRE(directive->configurations.size() == 1);
        const auto* config = directive->configurations[0];
        REQUIRE(config);
        REQUIRE(config->testName.size() == 3);
        CHECK(config->testName[0] == "dart");
        CHECK(config->testName[1] == "library");
        CHECK(config->testName[2] == "io");
        CHECK(strings(config->testValue, {"tr", "ue"}));
        CHECK(strings(config->uri, {"io", ".dart"}));
      } else if (name == "configs") {
        CHECK(strings(directive->uri, {"a", ".dart"}));
        REQUIRE(directive->configurations.size() == 2);
        const auto* first = directive->configurations[0];
        const auto* second = directive->configurations[1];
        REQUIRE(first);
        REQUIRE(second);
        REQUIRE(first->testName.size() == 1);
        CHECK(first->testName[0] == "flag");
        CHECK(!first->testValue);
        CHECK(strings(first->uri, {"b", ".dart"}));
        REQUIRE(second->testName.size() == 1);
        CHECK(second->testName[0] == "second");
        CHECK(strings(second->testValue, {"tr", "ue"}, true));
        CHECK(strings(second->uri, {"c", ".dart"}, true));
      } else {
        CHECK(name == "import");
        CHECK(strings(directive->uri, {"a", ".dart"}));
      }
    }
  }
  {
    constexpr std::string_view source = "void f(){ part('a' '.dart'); }";
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, source);
    const a::CallExpr* call = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* value = cursiv::ast_cast<a::CallExpr>(node)) call = value;
    const auto* callee =
        call ? cursiv::ast_cast<a::Ident>(call->callee) : nullptr;
    CHECK(callee && callee->name == "part" && call->args &&
          call->args->items.size() == 1 &&
          strings(cursiv::ast_cast<a::StringValue>(call->args->items[0]->value),
                  {"a", ".dart"}) &&
          owned(result));
  }
  {
    constexpr std::string_view source = "part(value) {}";
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, source);
    const auto* unit = cursiv::ast_cast<a::CompilationUnit>(result.value);
    const auto* function =
        unit && unit->declarations.size() == 1
            ? cursiv::ast_cast<a::TopLevelFunction>(unit->declarations[0])
            : nullptr;
    CHECK(function && function->name == "part" && owned(result));
  }
  for (const std::string_view source :
       {"import 'a' + '.dart';", "export 'a' 1;", "part ('a' '.dart');",
        "part of ('a' '.dart');", "import 'a' if(flag == true) 'b';",
        "import 'a' if(flag == 'tr' 1) 'b';", "import 'a' if(flag) 1;",
        "import 'a' '.dart'"}) {
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

}  // namespace dart2_uri_adjacency
