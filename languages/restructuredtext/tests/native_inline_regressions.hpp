#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "restructuredtext/CoreServices.hpp"
#include "restructuredtext/ast.hpp"
#include "restructuredtext/generated/Restructuredtext/Module.hpp"

// Docutils 0.23 Parser.parse controls; expectations are embedded for CI.
inline void native_inline_regressions() {
  namespace ast = restructuredtext::ast;
  const auto language = cursiv::createLanguage<
      restructuredtext::RestructuredtextCoreServices,
      restructuredtext::RestructuredtextSharedCoreServices,
      restructuredtext::install_core_module>();
  const auto factory =
      restructuredtext::generated::Restructuredtext::createParser();
  struct Case {
    std::string_view source;
    bool literal;
    std::string_view role;
    std::string_view text;
  };
  const Case cases[] = {
      {"``literal words``\n", true, "", "literal words"},
      {"``literal with ` inside``\n", true, "", "literal with ` inside"},
      {"``literal\\n\\*``\n", true, "", "literal\\n\\*"},
      {"`interpreted words`\n", false, "", "interpreted words"},
      {":emphasis:`role words`\n", false, "emphasis", "role words"},
      {":strong:`role words`\n", false, "strong", "role words"},
      {":literal:`role words`\n", false, "literal", "role words"},
      {":title-reference:`role words`\n", false, "title-reference",
       "role words"},
      {"`role words`:emphasis:\n", false, "emphasis", "role words"},
      {"`role words`:strong:\n", false, "strong", "role words"},
      {"`role words`:literal:\n", false, "literal", "role words"},
      {"`role words`:title-reference:\n", false, "title-reference",
       "role words"},
  };
  for (const auto& sample : cases) {
    // Both parse results borrow this source until every capture is checked.
    const std::string source(sample.source);
    const auto check = [&](const cursiv::ParseResult& r) {
      const auto* doc = r.valueAs<ast::Document>();
      REQUIRE(doc);
      CHECK(r.cst().text() == source);
      REQUIRE(doc->blocks.size() == 1);
      const auto* p = std::get_if<ast::Paragraph*>(&doc->blocks[0]);
      REQUIRE(p && *p);
      REQUIRE((*p)->spans.size() == 1);
      std::string_view text, role;
      if (sample.literal) {
        const auto* n = std::get_if<ast::Literal*>(&(*p)->spans[0]);
        REQUIRE(n && *n);
        text = (*n)->text;
      } else {
        const auto* n = std::get_if<ast::InterpretedText*>(&(*p)->spans[0]);
        REQUIRE(n && *n);
        text = (*n)->text;
        role = (*n)->role;
      }
      const auto captured = [&](std::string_view v) {
        if (v.empty()) return true;
        const auto at = reinterpret_cast<std::uintptr_t>(v.data());
        const auto begin = reinterpret_cast<std::uintptr_t>(source.data());
        return at >= begin && at - begin <= source.size() &&
               v.size() <= source.size() - (at - begin);
      };
      // Interpreted text owns its bytes, since it may hold decoded escapes.
      CHECK(text == sample.text);
      CHECK(role == sample.role);
      if (sample.literal) CHECK(captured(text));
      CHECK(captured(role));
      CHECK(!doc->parent);
      std::unordered_set<const cursiv::AstNode*> seen;
      const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
        if (!seen.insert(&node).second || node.cstNodeId >= r.cst().size()) {
          CHECK(!"unique typed ownership within the CST");
          return;
        }
        const auto& span = r.cst()[node.cstNodeId];
        CHECK(span.begin <= span.end);
        CHECK(span.end <= source.size());
        language.language.astReflection->visitProperties(
            node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
              CHECK(child.parent == &node);
              CHECK(r.cst().contains(node.cstNodeId, child.cstNodeId));
              self(self, child);
            });
      };
      walk(walk, *doc);
      CHECK(seen.size() == r.nodes().size());
    };
    check(cursiv::test::expectCleanParse(*language.language.parser, source,
                                         source));
    check(cursiv::test::expectCleanParse(*factory, source, source));
  }
  for (const auto& [text, link] :
       {std::pair{"`ref`_abc", false}, {"`ref`_été", false},
        {"`ref`_九", false}, {"`ref`_٣", false}, {"`ref`_.", true}}) {
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* document = parsed.valueAs<ast::Document>();
    REQUIRE(document && document->blocks.size() == 1);
    const auto* paragraph = std::get_if<ast::Paragraph*>(&document->blocks[0]);
    REQUIRE(paragraph && *paragraph && !(*paragraph)->spans.empty());
    const auto& first = (*paragraph)->spans.front();
    CHECK(std::holds_alternative<ast::Hyperlink*>(first) == link);
    CHECK(std::holds_alternative<ast::InterpretedText*>(first) == !link);
  }
  const std::string source = "`first` and `second`.\n";
  const auto r =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* doc = r.valueAs<ast::Document>();

  REQUIRE(doc);
  REQUIRE(doc->blocks.size() == 1);
  const auto* p = std::get_if<ast::Paragraph*>(&doc->blocks[0]);
  REQUIRE(p);
  REQUIRE(*p);
  REQUIRE((*p)->spans.size() == 4);
  const auto* first = std::get_if<ast::InterpretedText*>(&(*p)->spans[0]);
  const auto* second = std::get_if<ast::InterpretedText*>(&(*p)->spans[2]);
  REQUIRE(first);
  REQUIRE(*first);
  REQUIRE(second);
  REQUIRE(*second);
  CHECK((*first)->text == "first");
  CHECK((*second)->text == "second");
}
