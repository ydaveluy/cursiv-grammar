#include <bit>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <unordered_set>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "native_cases.hpp"
#include "stl/Coordinates.hpp"
#include "stl/CoreServices.hpp"
#include "stl/generated/Stl/Module.hpp"
namespace ast = stl::ast;
std::string bits(double value) {
  if (std::isnan(value)) return std::signbit(value) ? "-nan" : "nan";
  char text[17];
  std::snprintf(
      text, sizeof text, "%016llx",
      static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(value)));
  return text;
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<stl::StlCoreServices, stl::StlSharedCoreServices,
                             stl::install_core_module>();
  auto factory = stl::generated::Stl::createParser();

  for (const auto& c : stl_native::cases) {
    if (c.binary) continue;
    const auto source = cursiv::test::readFile(
        (std::filesystem::path(CURSIV_TEST_DIR) / "native" / c.file).string());
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto other = factory->parse(source, cursiv::kNoCancel);

    const auto* doc = result.valueAs<ast::Document>();
    const auto* second = other.valueAs<ast::Document>();
    CHECK(doc && second);
    if (!doc || !second) continue;
    CHECK(doc->binary == c.binary && doc->binary == second->binary &&
          doc->solids.size() == second->solids.size());
    CHECK(!result.references && !other.references);
    CHECK(result.cst().text() == source);
    const auto rootText = result.cst().text(doc->cstNodeId);
    CHECK(source.starts_with(rootText) &&
          std::string_view(source)
                  .substr(rootText.size())
                  .find_first_not_of(" \t\r\n\v\f") == std::string_view::npos);
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        CHECK(false);
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == &node &&
                  result.cst().contains(node.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    walk(walk, *doc);
    CHECK(seen.size() == result.nodes().size());
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    if (*c.code) {
      bool found = false;
      for (const auto& d : validation.diagnostics)
        found |= d.code && d.code->isString() && d.code->string() == c.code;
      CHECK(found);
    } else {
      CHECK(validation.diagnostics.empty());
      std::size_t index = 0;
      for (const auto* solid : doc->solids) {
        for (const auto* facet : solid->facets) {
          CHECK(index < c.facets.size());
          if (index >= c.facets.size()) continue;
          const auto& expected = c.facets[index++];
          const auto normal =
              facet->normal ? stl::coordinates(*facet->normal) : std::nullopt;
          CHECK(normal && facet->vertices.size() == 3 &&
                facet->attribute == expected.attribute);
          if (normal) {
            for (unsigned j = 0; j < 3; ++j)
              CHECK(bits((*normal)[j]) == expected.normal[j]);
          }
          for (unsigned v = 0; v < facet->vertices.size() && v < 3; ++v) {
            const auto point = stl::coordinates(*facet->vertices[v]);
            CHECK(point.has_value());
            if (point) {
              for (unsigned j = 0; j < 3; ++j)
                CHECK(bits((*point)[j]) == expected.vertices[v][j]);
            }
          }
        }
      }
      CHECK(index == c.facets.size());
    }
    for (const auto* node : result.nodes()) {
      if (const auto* triple = cursiv::ast_cast<ast::Triple>(node)) {
        const auto text = result.cst().text(triple->cstNodeId);
        CHECK(text.find(triple->i) != text.npos &&
              text.find(triple->j) != text.npos &&
              text.find(triple->k) != text.npos);
      }
    }
    if (doc->binary) {
      CHECK(doc->header ==
            source.substr(0, std::min(std::size_t(80), source.size())));
      CHECK(doc->countBytes ==
            std::string_view(source).substr(
                std::min(std::size_t(80), source.size()), 4));
      for (const auto* node : result.nodes()) {
        if (const auto* triple = cursiv::ast_cast<ast::Triple>(node)) {
          CHECK(triple->binary && triple->i.size() == 4 &&
                triple->j.size() == 4 && triple->k.size() == 4);
        }
      }
    } else {
      for (const auto* solid : doc->solids) {
        if (std::string_view(c.file) == "ascii-spaces.stl")
          CHECK(solid->name == "my mesh 2026");
        if (std::string_view(c.file) == "ascii-close-different.stl") {
          CHECK(solid->name == "open" && solid->endName == "other" &&
                solid->hasEnd);
        }
        if (std::string_view(c.file) == "ascii-close-omitted.stl")
          CHECK(solid->hasEnd && solid->endName.empty());
      }
    }
  }
  for (std::string_view number : {"nan()", "nan(123)", "NaN(payload_42)",
                                  "-nan(0xAF)", "+NaN(a)", "nan(123abc)"}) {
    const std::string source =
        "solid review\nfacet normal 0 0 2\nouter loop\nvertex " +
        std::string(number) +
        " 0 0\nvertex 0 1 0\nvertex 0 0 1\nendloop\nendfacet\nendsolid\n";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    const auto* doc = result.valueAs<ast::Document>();
    if (!doc || doc->solids.size() != 1 || doc->solids[0]->facets.size() != 1 ||
        doc->solids[0]->facets[0]->vertices.size() != 3) {
      CHECK(!"NaN payload facet");
      continue;
    }
    const auto* point = doc->solids[0]->facets[0]->vertices[0];
    const auto value = stl::coordinate(point->i, point->binary);
    CHECK(point->i == number && value && std::isnan(*value) &&
          std::signbit(*value) == number.starts_with('-'));
    CHECK(cursiv::test::validationHelper(language.language, source)
              .diagnostics.empty());
  }
  for (const char* dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    if (!std::filesystem::exists(dir)) continue;
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (entry.is_regular_file() && entry.path().extension() == ".stl") {
        const auto source = cursiv::test::readFile(entry.path().string());
        cursiv::test::expectCleanParse(*language.language.parser, source,
                                       entry.path().filename().string());
        CHECK(cursiv::test::validationHelper(language.language, source)
                  .diagnostics.empty());
      }
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("stl_grammar_test");
}
