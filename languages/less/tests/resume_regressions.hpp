#pragma once

#include <string>
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "less/CoreServices.hpp"
#include "less/ast.hpp"

namespace less_resume {
inline void run(const less::LessCoreServices& language) {
  namespace a = less::ast;

  const auto verify = [&](const cursiv::ParseResult& result,
                          std::string_view source) {
    CHECK(result.accepted && !result.cst().recovered() &&
          result.diagnostics.empty() && result.value);
    CHECK(result.cst().text() == source);
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        CHECK(!"duplicate child");
        return;
      }
      CHECK(node.cstNodeId < result.cst().size());
      if (node.cstNodeId < result.cst().size()) {
        const auto span = result.cst()[node.cstNodeId];
        CHECK(span.begin <= span.end && span.end <= source.size());
      }
      language.astReflection->visitProperties(
          node, [&](auto, auto, auto& child) {
            CHECK(child.parent == &node);
            CHECK(result.cst().contains(node.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    if (result.value) {
      CHECK(result.value->parent == nullptr);
      walk(walk, *result.value);
    }
    CHECK(seen.size() == result.nodes().size());
  };
  struct StringCase {
    std::string_view raw, value;
    bool escaped;
  };
  for (const auto& c : {StringCase{R"("a\"b")", R"(a\"b)", false},
                        StringCase{R"('a\'b')", R"(a\'b)", false},
                        StringCase{R"("a\\b")", R"(a\\b)", false},
                        StringCase{"\"a\r\nb\"", "a\nb", false},
                        StringCase{"\"a\\\r\nb\"", "a\\\nb", false},
                        StringCase{R"(~"a b")", "a b", true},
                        StringCase{R"(~'a\'b')", R"(a\'b)", true}}) {
    const std::string source = "@v: " + std::string(c.raw) + ";";
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    verify(result, source);
    unsigned found = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<a::StringLit>(node)) {
        ++found;
        CHECK(value->value == c.value && value->escaped == c.escaped);
        CHECK(result.cst().text(value->cstNodeId) == c.raw);
      }
    }
    CHECK(found == 1);
  }
  struct DimensionCase {
    std::string_view raw, unit;
    double value;
  };
  for (const auto& c :
       {DimensionCase{"+2px", "px", 2}, DimensionCase{"1rem", "rem", 1},
        DimensionCase{"-.5dvh", "dvh", -.5}, DimensionCase{"1VH", "VH", 1},
        DimensionCase{"1custom_unit", "custom_unit", 1}}) {
    const std::string source = "@v: " + std::string(c.raw) + ";";
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    verify(result, source);
    unsigned found = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<a::Measurement>(node)) {
        ++found;
        CHECK(value->value == c.value && value->unit == c.unit);
      }
    }
    CHECK(found == 1);
  }
  for (std::string_view gap : {" ", "/*comment*/"}) {
    const std::string source = "@v: 1" + std::string(gap) + "px; .a" +
                               std::string(gap) + ".b { v: foo bar; }";
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    verify(result, source);
    bool unit = false, selector = false, words = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<a::Measurement>(node))
        unit = value->unit.empty();
      if (const auto* value = cursiv::ast_cast<a::Selector>(node))
        selector = value->elements.size() == 2;
      if (const auto* value = cursiv::ast_cast<a::MulTerm>(node))
        words |= value->items.size() == 2;
    }
    CHECK(unit && selector && words);
  }
  {
    // `!important` ends a number, with or without a unit.
    const std::string source =
        "a{margin:0 !important;width:10px!important;left:1em}";
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    verify(result, source);
    std::string sizes;
    for (const auto* node : result.nodes())
      if (const auto* value = cursiv::ast_cast<a::Measurement>(node))
        sizes +=
            "[" + std::string(value->unit) + (value->important ? "!]" : "]");
    CHECK(sizes == "[!][px!][em]");
  }
  for (std::string_view separator : {",", ";"}) {
    const std::string source =
        ".m(@a:1px" + std::string(separator) + "@b:2rem){v:@a + @b;}";
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    verify(result, source);
    bool found = false;
    for (const auto* node : result.nodes())
      if (const auto* value = cursiv::ast_cast<a::MixinDef>(node))
        found = value->params.size() == 2;
    CHECK(found);
  }
  {
    const std::string source = ".m(@a:1,2;@b:3){v:1;}";
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    verify(result, source);
    bool found = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<a::MixinDef>(node)) {
        if (value->params.size() == 2) {
          if (const auto* first =
                  std::get_if<a::VariableDecl*>(&value->params[0]))
            found =
                *first && (*first)->value && (*first)->value->items.size() == 2;
        }
      }
    }
    CHECK(found);
  }
  {
    const std::string source = ".m(@a:1,@b:2;@c:3){v:1;}";
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    CHECK(result.cst().recovered() || !result.diagnostics.empty());
  }
  {
    const auto result = language.parser->parse("@@x:1;", cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (std::string_view source : {"@name:base;@v:@@name;", ".m(@@x:1){v:1;}"}) {
    const auto result = language.parser->parse(source, cursiv::kNoCancel);
    verify(result, source);
    cursiv::Document document(cursiv::TextDocument::create(
        "file:///valid.less", "less", 0, std::string(source)));
    document.language = &language;
    document.parseResult = language.parser->parse(source, cursiv::kNoCancel);
    if (document.parseResult.value)
      document.parseResult.value->parent = &document;
    const auto diagnostics = language.documentValidator->validateDocument(
        document, cursiv::kNoCancel);
    CHECK(diagnostics.empty());
  }
}
}  // namespace less_resume
