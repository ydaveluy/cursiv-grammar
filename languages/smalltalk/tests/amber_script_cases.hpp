#pragma once

#include <string>
#include <unordered_set>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"

namespace amber_script_cases {
inline void run(const auto& language) {
  struct Case {
    const char* id;
    const char* source;
    bool valid;
  };
  const Case cases[] = {
      {"empty-sequence", "", true},
      {"empty-periods", "...", true},
      {"separator-characters", "\v\f ﻿  1", true},
      {"ascii-name", "|name1| name1", true},
      {"spaced-block-parameter", "[: item | item]", true},
      {"commented-block-parameter", "[:\"name\" item : other | item]", true},
      {"empty-block", "[]", true},
      {"empty-parameter-block", "[: item |]", true},
      {"empty-block-periods", "[... ]", true},
      {"sequence-periods", "...1...2...^3...", true},
      {"temps-periods", "| x | ... x := 1... x", true},
      {"dynamic-array-periods", "{1...2...}", true},
      {"dynamic-array-empty-periods", "{...}", true},
      {"dynamic-dictionary-periods", "#{'a' -> 1... 'b' -> 2...}", true},
      {"dynamic-dictionary-empty-periods", "#{...}", true},
      {"parenthesized-association", "#{('a' -> 1)}", true},
      {"symbol-final-name", "#at:put", true},
      {"symbol-repeated-colon", "#a::b", true},
      {"symbol-selector", "#at:put:", true},
      {"bare-array-selector", "#(at:put a::b)", true},
      {"cascade-send", "1 foo; bar; + 2; at: 3", true},
      {"underscore-name", "x_y", false},
      {"underscore-parameter", "[: x_y | x]", false},
      {"underscore-symbol", "#foo_bar", false},
      {"question-selector", "1 ? 2", false},
      {"missing-parameter-name", "[: | 1]", false},
      {"missing-parameter-pipe", "[: item]", false},
      {"dictionary-non-association", "#{1}", false},
      {"dictionary-outer-other-send", "#{'a' -> 1 + 2}", false},
      {"dictionary-one-wrong-item", "#{'a' -> 1. 2}", false},
      {"dictionary-keyword-send", "#{foo at: 1}", false},
      {"cascade-no-send", "1; foo", false},
      {"cascade-variable", "receiver; foo", false},
      {"array-return", "{1...^2}", false},
      {"after-return", "^1...2", false},
  };
  for (const auto& test : cases) {
    const auto v =
        cursiv::test::validationHelper(language.language, test.source);
    const auto& r = v.document->parseResult;
    const bool clean =
        r.accepted && !r.cst().recovered() && v.diagnostics.empty();
    CHECK(clean == test.valid);
    if (!clean) continue;
    const auto* root = r.template valueAs<smalltalk::ast::Sequence>();
    REQUIRE(root);
    CHECK(root->parent == v.document.get());
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) -> void {
      const bool first_visit = seen.insert(&node).second;
      CHECK(first_visit);
      if (!first_visit) return;
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == &node);
            CHECK(r.cst().contains(node.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    walk(walk, *root);
    CHECK(seen.size() == r.nodes().size());
  }
  for (const auto& test :
       {std::pair{"#{1}", "smalltalk.dictionary-association"},
        std::pair{"#{'a' -> 1 + 2}", "smalltalk.dictionary-association"},
        std::pair{"1; foo", "smalltalk.cascade-send"},
        std::pair{"receiver; foo", "smalltalk.cascade-send"}}) {
    const auto v =
        cursiv::test::validationHelper(language.language, test.first);
    const auto& r = v.document->parseResult;
    bool found = false;
    for (const auto& d : v.diagnostics)
      found |= d.code && d.code->isString() && d.code->string() == test.second;
    REQUIRE(r.accepted);
    REQUIRE(!r.cst().recovered());
    CHECK(r.diagnostics.empty());
    CHECK(found);
  }
  const auto r = language.language.parser->parse(
      "[: item | ... item]. {1...2...}. #{'a' -> 1...}. #at:put",
      cursiv::kNoCancel);
  const auto* root = r.template valueAs<smalltalk::ast::Sequence>();
  REQUIRE(root);
  REQUIRE(root->statements.size() == 4);
  const auto* block =
      cursiv::ast_cast<smalltalk::ast::Block>(root->statements[0]);
  const auto* array =
      cursiv::ast_cast<smalltalk::ast::DynamicArray>(root->statements[1]);
  const auto* dict =
      cursiv::ast_cast<smalltalk::ast::DynamicDictionary>(root->statements[2]);
  const auto* symbol =
      cursiv::ast_cast<smalltalk::ast::SymbolLiteral>(root->statements[3]);
  const auto* body =
      block && block->body && block->body->statements.size() == 1
          ? cursiv::ast_cast<smalltalk::ast::VarRef>(block->body->statements[0])
          : nullptr;
  REQUIRE(block);
  REQUIRE(block->params.size() == 1);
  CHECK(block->params[0] == "item");
  REQUIRE(body);
  CHECK(block->body->parent == block);
  CHECK(body->name == "item");
  REQUIRE(array);
  CHECK(array->items.size() == 2);
  REQUIRE(dict);
  CHECK(dict->items.size() == 1);
  REQUIRE(symbol);
  CHECK(symbol->name == "at:put");
}
}  // namespace amber_script_cases
