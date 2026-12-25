#pragma once

#include <algorithm>
#include <string>
#include <unordered_set>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "deep_projection_tests.hpp"
#include "javadoc/Content.hpp"
#include "nested_cases.hpp"

namespace javadoc_nested {
inline std::string joined(const std::vector<std::string>& values) {
  std::string out;
  for (const auto& value : values) {
    if (!out.empty()) out += ',';
    out += value;
  }
  return out;
}

template <class Language>
void run(const Language& language) {
  namespace ast = javadoc::ast;
  javadoc_deep::run(language);

  for (const auto& test : cases) {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser, test.source, test.source);
    const auto* doc = parsed.template valueAs<ast::Documentation>();
    std::unordered_set<const cursiv::AstNode*> seen;
    std::vector<std::string> names, edges;
    unsigned braces = 0;
    bool owned = true, raw = true;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      if (const auto* tag = cursiv::ast_cast<ast::InlineTag>(&node)) {
        names.emplace_back(tag->name);
        const auto text = javadoc::raw_inline_content(*tag);
        raw &= parsed.cst().text(tag->cstNodeId) ==
               "{@" + std::string(tag->name) + text + "}";
        raw &= tag->open == "{@" && tag->close == "}";
        const bool structured = tag->name == "summary" ||
                                tag->name == "return" || tag->name == "link" ||
                                tag->name == "linkplain" ||
                                tag->name == "index";
        raw &= tag->structured == structured;
        raw &= structured ? tag->content.empty() : tag->parts.empty();
        for (const auto* parent = tag->parent; parent;
             parent = parent->parent) {
          if (const auto* outer = cursiv::ast_cast<ast::InlineTag>(parent)) {
            edges.emplace_back(std::string(outer->name) + ">" +
                               std::string(tag->name));
            break;
          }
          if (const auto* outer = cursiv::ast_cast<ast::BlockTag>(parent)) {
            edges.emplace_back(std::string(outer->name) + ">" +
                               std::string(tag->name));
            break;
          }
        }
      }
      if (const auto* brace = cursiv::ast_cast<ast::InlineBrace>(&node)) {
        ++braces;
        raw &= brace->open == "{" && brace->close == "}";
        std::string text = "{";
        for (const auto& part : brace->parts)
          javadoc::append_item_source(text, part);
        text += '}';
        raw &= parsed.cst().text(brace->cstNodeId) == text;
      }
      language.language.astReflection->visitProperties(
          node,
          [&](std::string_view, std::uint32_t, const cursiv::AstNode& child) {
            owned &= child.parent == &node &&
                     parsed.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    if (doc) walk(walk, *doc);
    std::sort(edges.begin(), edges.end());
    CHECK(parsed.cst().text() == test.source && doc && raw && owned &&
          seen.size() == parsed.nodes().size() && joined(names) == test.names &&
          joined(edges) == test.edges && braces == test.braces);
  }
  for (const auto source : invalid) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK((!parsed.accepted || parsed.cst().recovered() ||
           !parsed.diagnostics.empty()));
  }
}
}  // namespace javadoc_nested
