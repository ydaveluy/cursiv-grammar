#pragma once

#include <string>
#include <unordered_set>

#include "bcpl/SectionTagTranslator.hpp"
#include "bcpl/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace bcpl_sections {
namespace ast = bcpl::ast;

inline void ownership(const auto& services, const cursiv::ParseResult& parsed,
                      std::string_view source) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  CHECK(parsed.cst().text() == source);
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
    REQUIRE(seen.insert(&node).second);
    REQUIRE(node.cstNodeId < parsed.cst().size());
    const auto& span = parsed.cst()[node.cstNodeId];
    CHECK(span.begin <= span.end);
    CHECK(span.end <= source.size());
    services.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          CHECK(child.parent == &node);
          CHECK(parsed.cst().contains(node.cstNodeId, child.cstNodeId));
          self(self, child);
        });
  };
  visit(visit, *parsed.value);
  CHECK(seen.size() == parsed.nodes().size());
}
inline void run(const auto& services) {
  constexpr std::string_view kUri = "file:///sections.bcpl";
  const auto read = [&](std::string_view text) {
    return cursiv::parseDocumentText(services, kUri, text, cursiv::kNoCancel);
  };
  const bcpl::SectionTagTranslator translator;
  const std::string ancestor = "LET start() BE $(A $(B $(C RETURN $)A";
  const auto close = ancestor.rfind("$)A");
  const std::string expanded =
      ancestor.substr(0, close) + "} } " + ancestor.substr(close);
  cursiv::SourceTranslation translation(ancestor);
  translator.translate(kUri, ancestor, translation, cursiv::kNoCancel);
  translation.finish();
  const auto mapped =
      translation.original({static_cast<cursiv::TextOffset>(close),
                            static_cast<cursiv::TextOffset>(close + 4)});
  CHECK(translation.errors().empty());
  CHECK(translation.text() == expanded);
  CHECK(mapped.begin == close);
  CHECK(mapped.end == close);
  const auto parsed = read(ancestor);
  REQUIRE(parsed.accepted);
  REQUIRE(!parsed.cst().recovered());
  CHECK(parsed.diagnostics.empty());
  ownership(services, parsed, ancestor);
  REQUIRE(parsed.cst().translation());
  CHECK(parsed.cst().translation()->text() == expanded);
  unsigned outer = 0, implicit = 0;
  for (const auto* node : parsed.nodes()) {
    if (const auto* block = cursiv::ast_cast<ast::CompoundStmt>(node)) {
      if (block->openTag == "A" && block->closeTag == "A")
        ++outer;
      else if ((block->openTag == "B" || block->openTag == "C") &&
               block->closeTag.empty()) {
        CHECK(parsed.cst()[block->cstNodeId].end == close);
        ++implicit;
      }
    }
  }
  CHECK(outer == 1);
  CHECK(implicit == 2);

  const std::string families =
      "MANIFEST $(M x=1 $)M\nSTATIC $(S y=2 $)S\nGLOBAL $(G z:3 $)G\n"
      "LET start() BE $(B LET a=1\n$(C RETURN $)C $)B";
  const auto family = read(families);
  unsigned found = 0;
  for (const auto* node : family.nodes()) {
    if (const auto* n = cursiv::ast_cast<ast::ManifestDecl>(node))
      found += n->openTag == "M" && n->closeTag == "M" && n->items.size() == 1;
    if (const auto* n = cursiv::ast_cast<ast::StaticDecl>(node))
      found += n->openTag == "S" && n->closeTag == "S" && n->items.size() == 1;
    if (const auto* n = cursiv::ast_cast<ast::GlobalDecl>(node))
      found += n->openTag == "G" && n->closeTag == "G" && n->items.size() == 1;
    if (const auto* n = cursiv::ast_cast<ast::Block>(node))
      found += n->openTag == "B" && n->closeTag == "B" &&
               n->declarations.size() == 1;
    if (const auto* n = cursiv::ast_cast<ast::CompoundStmt>(node))
      found +=
          n->openTag == "C" && n->closeTag == "C" && n->commands.size() == 1;
  }
  REQUIRE(family.accepted);
  REQUIRE(!family.cst().recovered());
  CHECK(family.diagnostics.empty());
  CHECK(found == 5);
  ownership(services, family, families);

  const std::string declarations = "LET start() BE $(B MANIFEST $(M x=1 $)B";
  const auto declarationResult = read(declarations);
  unsigned declarationOuter = 0, declarationInner = 0;
  for (const auto* node : declarationResult.nodes()) {
    if (const auto* n = cursiv::ast_cast<ast::Block>(node))
      declarationOuter += n->openTag == "B" && n->closeTag == "B" &&
                          n->declarations.size() == 1 && n->commands.empty();
    if (const auto* n = cursiv::ast_cast<ast::ManifestDecl>(node))
      declarationInner +=
          n->openTag == "M" && n->closeTag.empty() && n->items.size() == 1;
  }
  REQUIRE(declarationResult.accepted);
  REQUIRE(!declarationResult.cst().recovered());
  CHECK(declarationResult.diagnostics.empty());
  CHECK(declarationOuter == 1);
  CHECK(declarationInner == 1);
  ownership(services, declarationResult, declarations);

  const std::string empty = "MANIFEST $(M $)M\nSTATIC $(S $)S\nGLOBAL $(G $)G";
  const auto emptyResult = read(empty);
  unsigned empties = 0;
  for (const auto* node : emptyResult.nodes()) {
    if (const auto* n = cursiv::ast_cast<ast::ManifestDecl>(node))
      empties += n->openTag == "M" && n->closeTag == "M" && n->items.empty();
    if (const auto* n = cursiv::ast_cast<ast::StaticDecl>(node))
      empties += n->openTag == "S" && n->closeTag == "S" && n->items.empty();
    if (const auto* n = cursiv::ast_cast<ast::GlobalDecl>(node))
      empties += n->openTag == "G" && n->closeTag == "G" && n->items.empty();
  }
  REQUIRE(emptyResult.accepted);
  REQUIRE(!emptyResult.cst().recovered());
  CHECK(emptyResult.diagnostics.empty());
  CHECK(empties == 3);
  ownership(services, emptyResult, empty);

  for (const char* text :
       {"LET start() BE $(outer RETURN $)outer",
        "LET start() BE $(outer $(inner RETURN $)outer",
        "LET start() BE $(A { RETURN $)A",
        "LET start() BE $(A $(A RETURN $)A $)A",
        "LET start() BE $(12._tag RETURN $)12._tag",
        "LET start() BE $(A /* $(bad /* $)A */ $)bad */ // $)A\nRETURN $)A",
        R"bcpl(LET text() = "$(fake $)fake")bcpl",
        "LET text() = \"left* // $(fake $)A *\"quote*\"\n *right\"",
        "LET dollar() = '$'", "LET brace() = '}'", "LET start() BE $( RETURN }",
        "LET start() BE { RETURN $)", "LET start() BE { LET x=1 }",
        "MANIFEST $(M x=1; $)M\nSTATIC $(S y=2; $)S\nGLOBAL $(G z:3; $)G",
        "SECTION \"$(fake $)fake\"\nLET start() BE { RETURN }",
        "SECTION \"*#u\"$)fake\"\nLET f() BE { RETURN }",
        "SECTION \"*#G\"$)fake\"\nLET f() BE { RETURN }",
        "SECTION \"* // comment\n *\"$)fake\"\nLET f() BE { RETURN }",
        "SECTION \"*\r\"$)fake\"\nLET f() BE { RETURN }",
        "LET quote() = '''\nLET f() BE $(A $(B RETURN $)A"}) {
    const auto result = read(text);
    REQUIRE(result.accepted);
    REQUIRE(!result.cst().recovered());
    CHECK(result.diagnostics.empty());
    ownership(services, result, text);
  }

  // Unknown/mismatched tags receive a local diagnostic. The old native
  // frontend's outermost recovery is not established as an invalidity oracle.
  for (const char* text :
       {"LET start() BE $(A RETURN }", "LET start() BE $(A RETURN $)B",
        "LET start() BE $(A RETURN $)a",
        "LET f() BE $(A x:= '*#u''; RETURN $)B"}) {
    const std::string source(text);
    const auto at = source.rfind("$)");
    const auto closer = at == std::string::npos ? source.rfind('}') : at;
    const auto result = read(source);
    bool located = false;
    for (const auto& diagnostic : result.diagnostics)
      located |= diagnostic.kind == cursiv::DiagnosticKind::ConversionError &&
                 diagnostic.begin == closer &&
                 diagnostic.end == source.size() && !diagnostic.message.empty();
    CHECK(located);
  }
  // An unclosed source is not silently completed at EOF by the translator.
  const std::string range = "$(tag..";
  cursiv::SourceTranslation untouched(range);
  translator.translate(kUri, range, untouched, cursiv::kNoCancel);
  untouched.finish();
  CHECK(untouched.text() == range);
  CHECK(untouched.errors().empty());
}
}  // namespace bcpl_sections
