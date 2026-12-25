#pragma once

#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "sapf/ast.hpp"

namespace sapf_bindings {
namespace ast = sapf::ast;

inline void parents(const auto& language, const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  bool okay = true;
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
    if (!seen.insert(&node).second) {
      okay = false;
      return;
    }
    language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          okay &= child.parent == &node &&
                  parsed.cst().contains(node.cstNodeId, child.cstNodeId);
          self(self, child);
        });
  };
  visit(visit, *parsed.value);
  CHECK(okay && seen.size() == parsed.nodes().size());
}
inline void run(const auto& language) {
  const std::string source =
      "1 = x 1 2 3 = (a b c) [1 2 3] = [left right] "
      "= (name? a=b) '123abc 'name? foo=bar =name 'it's \\a? b! [a? b!]";
  const auto parsed = cursiv::test::expectCleanParse(*language.parser, source);

  parents(language, parsed);
  const auto* root = cursiv::ast_cast<ast::File>(parsed.value);
  REQUIRE(root);
  unsigned single = 0, stack = 0, list = 0, quoted = 0, word = 0, functions = 0;
  for (const auto* item : root->items) {
    if (const auto* binding = cursiv::ast_cast<ast::Binding>(item)) {
      if (binding->kind == ast::BindingKind::single) {
        REQUIRE(binding->names.size() == 1);
        CHECK(binding->names[0] == "x");
        ++single;
      } else if (binding->kind == ast::BindingKind::list) {
        REQUIRE(binding->names.size() == 2);
        CHECK(binding->names[0] == "left");
        CHECK(binding->names[1] == "right");
        ++list;
      } else {
        REQUIRE((binding->names.size() == 3 && binding->names[0] == "a" &&
                 binding->names[1] == "b" && binding->names[2] == "c") ||
                (binding->names.size() == 2 && binding->names[0] == "name?" &&
                 binding->names[1] == "a=b"));
        ++stack;
      }
    }
    if (const auto* symbol = cursiv::ast_cast<ast::Word>(item)) {
      if (symbol->prefix == ast::WordPrefix::quote) {
        REQUIRE(symbol->name == "123abc" || symbol->name == "name?" ||
                symbol->name == "it's");
        ++quoted;
      } else {
        REQUIRE(symbol->name == "foo=bar" || symbol->name == "=name");
        ++word;
      }
    }
    if (const auto* function = cursiv::ast_cast<ast::FunctionLiteral>(item)) {
      REQUIRE(function->params.size() == 2);
      CHECK(function->params[0]->name == "a?");
      CHECK(function->params[1]->name == "b!");
      REQUIRE(function->body);
      REQUIRE(function->body->items.size() == 2);
      ++functions;
    }
  }
  CHECK(single == 1);
  CHECK(stack == 2);
  CHECK(list == 1);
  CHECK(quoted == 3);
  CHECK(word == 2);
  CHECK(functions == 1);

  for (const char* text :
       {"1 = x", "1 2 = (a b)", "[1 2]=[a b]", "= (a ; comment\n b)",
        "= [123 + name?]", "{ :name? 1 :123 2 }", ",123 .name? `a=b"}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, text, text);

    parents(language, result);
  }
  for (const char* text : {"=", "= ()", "= []", "= ([a b])", "= [[a b]]",
                           "= (a,b)", "= \"name\"", "= (a", "= [a"}) {
    const auto result = language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace sapf_bindings
