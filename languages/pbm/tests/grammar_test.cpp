#include <algorithm>
#include <filesystem>
#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "native_cases.hpp"
#include "pbm/Bitmap.hpp"
#include "pbm/CoreServices.hpp"
#include "pbm/generated/Pbm/Module.hpp"
namespace ast = pbm::ast;

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<pbm::PbmCoreServices, pbm::PbmSharedCoreServices,
                             pbm::install_core_module>();
  const auto factory = pbm::generated::Pbm::createParser();

  for (const auto& c : pbm_native::cases) {
    if (std::ranges::find(pbm_native::gaps, std::string_view(c.file)) !=
        pbm_native::gaps.end())
      continue;
    const auto text = cursiv::test::readFile(
        (std::filesystem::path(CURSIV_TEST_DIR) / "native" / c.file).string());
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto other = factory->parse(text, cursiv::kNoCancel);

    CHECK(!result.references && !other.references);
    const auto* doc = result.valueAs<ast::Document>();
    const auto* second = other.valueAs<ast::Document>();
    CHECK(doc && second && result.cst().text(doc->cstNodeId) == text);
    if (!doc || !second) continue;
    CHECK(doc->images.size() == second->images.size() &&
          doc->trailing == second->trailing);
    std::unordered_set<const cursiv::AstNode*> seen;
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) -> void {
      CHECK(seen.insert(&node).second);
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
        cursiv::test::validationHelper(language.language, text);
    if (*c.code) {
      bool found = false;
      for (const auto& d : validation.diagnostics)
        found |= d.code && d.code->isString() && d.code->string() == c.code;
      for (const auto& d : validation.diagnostics) {
        const std::string_view name(c.file);
        if (name == "magic.pbm") CHECK(d.range.begin == 0 && d.range.end == 2);
        if (name == "width.pbm") CHECK(d.range.begin == 3 && d.range.end == 4);
        if (name == "pixel.pbm" || name == "short-binary.pbm")
          CHECK(d.range.begin == 7 && d.range.end == 8);
        if (name == "trailing-pixel.pbm")
          CHECK(d.range.begin == 8 && d.range.end == 9);
      }
      CHECK(found);
    } else {
      CHECK(validation.diagnostics.empty() && doc->trailing.empty());
      CHECK(doc->images.size() == c.images.size());
      for (std::size_t i = 0; i < doc->images.size() && i < c.images.size();
           ++i) {
        const auto& expected = c.images[i];
        const auto& image = *doc->images[i];
        const auto value = pbm::read_bitmap(image);
        std::string pixels;
        for (bool bit : value.pixels) pixels += bit ? '1' : '0';
        CHECK(value && image.magic == expected.magic &&
              value.width == expected.width &&
              value.height == expected.height && pixels == expected.pixels);
      }
    }
    for (std::size_t i = 0; i < doc->images.size() && i < second->images.size();
         ++i) {
      const auto& a = *doc->images[i];
      const auto& b = *second->images[i];
      CHECK(a.magic == b.magic && a.width == b.width && a.height == b.height &&
            a.separator == b.separator && a.raster == b.raster);
      for (const auto field : {std::pair{"magic", a.magic},
                               {"width", a.width},
                               {"height", a.height},
                               {"separator", a.separator},
                               {"raster", a.raster}}) {
        bool found = false;
        for (auto id = result.cst().subtreeBegin(a.cstNodeId); id < a.cstNodeId;
             ++id) {
          if (result.cst().grammar()->recordWrites(result.cst()[id],
                                                   field.first)) {
            found = true;
            CHECK(result.cst().text(id) == field.second);
          }
        }
        for (const auto& d : validation.diagnostics) {
          const std::string_view name(c.file);
          if (name == "magic.pbm")
            CHECK(d.range.begin == 0 && d.range.end == 2);
          if (name == "width.pbm")
            CHECK(d.range.begin == 3 && d.range.end == 4);
          if (name == "pixel.pbm" || name == "short-binary.pbm")
            CHECK(d.range.begin == 7 && d.range.end == 8);
          if (name == "trailing-pixel.pbm")
            CHECK(d.range.begin == 8 && d.range.end == 9);
        }
        CHECK(found || field.second.empty());
      }
    }
  }
  for (const char* dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (entry.is_regular_file() && entry.path().extension() == ".pbm") {
        const auto text = cursiv::test::readFile(entry.path().string());
        cursiv::test::expectCleanParse(*language.language.parser, text,
                                       entry.path().filename().string());
        CHECK(cursiv::test::validationHelper(language.language, text)
                  .diagnostics.empty());
      }
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("pbm_grammar_test");
}
