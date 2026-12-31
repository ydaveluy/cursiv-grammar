#include <filesystem>
#include <string>
#include <unordered_set>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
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

  // An entire PBM header and its pixels may occur inside a binary row.
  for (const std::string raster :
       {"XP1 1 1 0", "XP4 8 1 !", "P1 1 1 0P4 8 1 !", "XP4 8 1 !P1 1 1 0",
        "XP4 8 1 !P4", "XP1 1 1 0P4 999 3 !"}) {
    const auto frame =
        "P4 " + std::to_string(8 * raster.size()) + " 1 " + raster;
    for (const std::string between : {"", "P1 1 1 0"}) {
      const auto text = frame + between + "P4 8 1 X";
      const auto validation =
          cursiv::test::validationHelper(language.language, text);
      CHECK(validation.diagnostics.empty());
      const auto& result = validation.document->parseResult;
      const auto* doc = result.valueAs<ast::Document>();
      const auto count = between.empty() ? 2u : 3u;
      CHECK(doc && doc->images.size() == count);
      if (!doc || doc->images.size() != count) continue;
      const auto& image = *doc->images.front();
      CHECK(image.magic == "P4" && image.raster == raster);
      CHECK(result.cst().text(image.cstNodeId) == frame);
      CHECK(doc->images.back()->raster == "X");
      CHECK(result.cst().text(doc->images.back()->cstNodeId) == "P4 8 1 X");
    }
  }

  {
    const auto text = "P4 8 1 0P4 72 1 XP1 1 1 0P4 8 1 X";
    const auto validation =
        cursiv::test::validationHelper(language.language, text);
    CHECK(validation.diagnostics.empty());
    const auto* doc = validation.document->parseResult.valueAs<ast::Document>();
    REQUIRE(doc && doc->images.size() == 3);
    CHECK(doc->images[0]->raster == "0");
    CHECK(doc->images[1]->raster == "XP1 1 1 0");
    CHECK(doc->images[2]->raster == "X");
  }

  {
    const auto invalid = "P4! 8 1 1:XP4 8 1 X";
    CHECK(!cursiv::test::validationHelper(language.language, invalid)
               .diagnostics.empty());
  }

  {
    const auto text = "P1 1 1 # P4\n0P4 17 3 XP1 1 1 0P4 72 1 XP4 8 1 !P4 8 1 ";
    const auto validation =
        cursiv::test::validationHelper(language.language, text);
    REQUIRE(validation.diagnostics.size() == 1);
    const auto& d = validation.diagnostics.front();
    CHECK(d.code && d.code->isString() && d.code->string() == "pbm.raster");
    CHECK(d.range.begin == std::string_view(text).size() &&
          d.range.end == d.range.begin);
  }

  for (const std::string raster :
       {"XP1 2!", "XP4 3!", "XP1 12 ", "XXP1 9 9 ", "P1P2P4", " P4"}) {
    const auto text =
        "P4 " + std::to_string(8 * raster.size()) + " 1 " + raster +
        "P4 8 1 #P1 1 1 0";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* doc = result.valueAs<ast::Document>();
    CHECK(doc && doc->images.size() == 3);
    if (!doc || doc->images.size() != 3) continue;
    CHECK(doc->images[0]->raster == raster);
    CHECK(doc->images[1]->raster == "#");
    CHECK(doc->images[2]->magic == "P1");
    CHECK(cursiv::test::validationHelper(language.language, text)
              .diagnostics.empty());
  }

  {
    const auto text = "P1\n# size\n2 1\n0# first\r\n  # second\n1";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text);
    const auto* doc = result.valueAs<ast::Document>();
    REQUIRE(doc && doc->images.size() == 1);
    const auto bitmap = pbm::read_bitmap(*doc->images.front());
    CHECK(bitmap && bitmap.pixels == std::vector<bool>{false, true});
  }

  for (const auto& c : pbm_native::cases) {
    const auto text = cursiv::test::readFile(
        (std::filesystem::path(CURSIV_TEST_DIR) / "native" / c.file).string());
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, c.file);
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
      CHECK(validation.diagnostics.size() == 1);
      bool found = false;
      for (const auto& d : validation.diagnostics) {
        found |= d.code && d.code->isString() && d.code->string() == c.code;
        const std::string_view name(c.file);
        if (name == "magic.pbm") CHECK(d.range.begin == 0 && d.range.end == 2);
        if (name == "width.pbm") CHECK(d.range.begin == 3 && d.range.end == 4);
        if (name == "pixel.pbm" || name == "short-binary.pbm")
          CHECK(d.range.begin == 7 && d.range.end == 8);
        if (name == "trailing-pixel.pbm" || name == "trailing-byte.pbm")
          CHECK(d.range.begin == 8 && d.range.end == 9);
        if (name == "missing-height.pbm" || name == "missing-separator.pbm" ||
            name == "sequence-short-raster.pbm" || name == "short-plain.pbm")
          CHECK(d.range.begin == text.size() && d.range.end == text.size());
        if (name == "leading-space.pbm")
          CHECK(d.range.begin == 0 && d.range.end == 2);
        if (name == "pixel-vtab.pbm")
          CHECK(d.range.begin == 7 && d.range.end == 8);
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
