#pragma once

#include <string>
#include <unordered_set>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "javadoc/Content.hpp"

namespace javadoc_deep {
inline std::string source(unsigned depth) {
  std::string text;
  for (unsigned i = 0; i < depth; ++i) text += "{@summary pre {[";
  text += "{@literal end}";
  for (unsigned i = 0; i < depth; ++i) text += "]}}";
  return text;
}

// A node built by hand: the test owns it, not a parse result.
template <class T>
T* make_node(std::vector<cursiv::AstNodePtr>& nodes) {
  nodes.push_back(cursiv::detail::new_ast_node<T>());
  return static_cast<T*>(nodes.back().get());
}

template <class Language>
void run(const Language& language) {
  namespace ast = javadoc::ast;
  // Real parsed nesting checks source projection, complete reachability and
  // every owner; the larger direct AST then tests the public projection API
  // independently of either parser backend's own recursion limits.
  constexpr unsigned parsedDepth = 64;
  const auto tagSource = source(parsedDepth);
  const std::string parsedSource = "/** " + tagSource + " */";
  const auto parsed =
      cursiv::test::expectCleanParse(*language.language.parser, parsedSource);
  const auto* doc = parsed.template valueAs<ast::Documentation>();
  const auto* outer = doc && doc->description.size() == 3
                          ? std::get_if<ast::InlineTag*>(&doc->description[1])
                          : nullptr;
  std::unordered_set<const cursiv::AstNode*> seen;
  std::vector<const cursiv::AstNode*> work;
  if (doc) work.push_back(doc);
  unsigned tags = 0, braces = 0;
  while (!work.empty()) {
    const auto* node = work.back();
    work.pop_back();
    const bool unvisited = seen.insert(node).second;
    CHECK(unvisited);
    if (!unvisited) continue;
    if (const auto* tag = cursiv::ast_cast<ast::InlineTag>(node)) {
      ++tags;
      CHECK(tag->open == "{@");
      CHECK(tag->close == "}");
    }
    if (const auto* brace = cursiv::ast_cast<ast::InlineBrace>(node)) {
      ++braces;
      CHECK(brace->open == "{");
      CHECK(brace->close == "}");
    }
    language.language.astReflection->visitProperties(
        *node,
        [&](std::string_view, std::uint32_t, const cursiv::AstNode& child) {
          CHECK(child.parent == node);
          CHECK(parsed.cst().contains(node->cstNodeId, child.cstNodeId));
          work.push_back(&child);
        });
  }
  std::string projected;
  if (outer && *outer)
    javadoc::append_item_source(projected, ast::Item{*outer});
  CHECK(projected == tagSource);
  CHECK(seen.size() == parsed.nodes().size());
  CHECK(tags == parsedDepth + 1);
  CHECK(braces == parsedDepth);

  constexpr unsigned deep = 16384;
  std::vector<cursiv::AstNodePtr> nodes;
  auto* leaf = make_node<ast::InlineTag>(nodes);
  leaf->open = "{@";
  leaf->name = "literal";
  leaf->content = " end";
  leaf->close = "}";
  auto* top = leaf;
  for (unsigned i = 0; i < deep; ++i) {
    auto* brace = make_node<ast::InlineBrace>(nodes);
    brace->open = "{";
    brace->close = "}";
    brace->parts.push_back(ast::Item{std::string_view("[")});
    brace->parts.push_back(ast::Item{top});
    brace->parts.push_back(ast::Item{std::string_view("]")});
    top->parent = brace;
    auto* tag = make_node<ast::InlineTag>(nodes);
    tag->open = "{@";
    tag->name = "summary";
    tag->close = "}";
    tag->structured = true;
    tag->parts.push_back(ast::Item{std::string_view(" pre ")});
    tag->parts.push_back(ast::Item{brace});
    brace->parent = tag;
    top = tag;
  }
  const auto expected = source(deep);
  constexpr std::string_view prefix = "{@summary";
  const auto body =
      expected.substr(prefix.size(), expected.size() - prefix.size() - 1);
  std::string whole = "prefix:";
  javadoc::append_item_source(whole, ast::Item{top});
  std::string content = "prefix:";
  javadoc::append_inline_content(content, *top);
  REQUIRE(top->parent == nullptr);
  const auto* current = top;
  for (unsigned i = 0; i < deep; ++i) {
    const auto* group = current->parts.size() == 2
                            ? std::get_if<ast::InlineBrace*>(&current->parts[1])
                            : nullptr;
    const auto* next = group && *group && (*group)->parts.size() == 3
                           ? std::get_if<ast::InlineTag*>(&(*group)->parts[1])
                           : nullptr;
    REQUIRE(group && *group);
    REQUIRE(next && *next);
    REQUIRE((*group)->parent == current);
    REQUIRE((*next)->parent == *group);
    current = *next;
  }
  CHECK(current == leaf);
  CHECK(whole == "prefix:" + expected);
  CHECK(content == "prefix:" + body);
  CHECK(javadoc::raw_inline_content(*top) == body);
  CHECK(javadoc::inline_content(*top) == body.substr(1));
}
}  // namespace javadoc_deep
