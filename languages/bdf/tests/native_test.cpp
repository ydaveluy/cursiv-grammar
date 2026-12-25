#include <string>
#include <unordered_set>

#include "NativeCases.hpp"
#include "NativeView.hpp"
#include "bdf/CoreServices.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<bdf::BdfCoreServices, bdf::BdfSharedCoreServices,
                             bdf::install_core_module>();
  unsigned native = 0;
  for (const auto& c : nativeCases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native-cases/" + std::string(c.file));
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* font = cursiv::ast_cast<bdf::ast::Font>(result.value);
    REQUIRE(font);

    CHECK(result.cst().text() == source);
    if (c.native) {
      ++native;
      CHECK(native_view::font(*font) == cursiv::JsonValue::parse(c.nativeFont));
    }
    std::vector<std::string_view> header, metrics;
    const bdf::ast::Properties* properties = nullptr;
    const bdf::ast::Char* glyph = nullptr;
    for (const auto& part : font->parts) {
      if (const auto* p = std::get_if<bdf::ast::Directive*>(&part); p && *p)
        header.push_back((*p)->keyword);
      if (const auto* p = std::get_if<bdf::ast::Properties*>(&part); p && *p)
        properties = *p;
      if (const auto* p = std::get_if<bdf::ast::Char*>(&part); p && *p)
        glyph = *p;
    }
    const std::vector<std::string_view> expectedHeader =
        c.name == "header-order"
            ? std::vector<std::string_view>{"FONTBOUNDINGBOX", "SIZE", "FONT",
                                            "CHARS"}
            : std::vector<std::string_view>{"FONT", "SIZE", "FONTBOUNDINGBOX",
                                            "CHARS"};
    CHECK(header == expectedHeader);
    REQUIRE(font->parts.size() == 6);
    REQUIRE(properties);
    REQUIRE(glyph);
    for (const auto& part : glyph->parts) {
      if (const auto* p = std::get_if<bdf::ast::Directive*>(&part); p && *p)
        metrics.push_back((*p)->keyword);
    }
    const std::vector<std::string_view> expectedMetrics =
        c.name == "glyph-order"
            ? std::vector<std::string_view>{"ENCODING", "DWIDTH", "SWIDTH",
                                            "BBX"}
            : std::vector<std::string_view>{"ENCODING", "SWIDTH", "DWIDTH",
                                            "BBX"};
    CHECK(metrics == expectedMetrics);
    REQUIRE(glyph->parts.size() == 5);
    CHECK(bdf::argument(bdf::find_directive(glyph->parts, "SWIDTH"), 0) ==
          "500");
    const auto* encoding = bdf::find_directive(glyph->parts, "ENCODING");
    REQUIRE(encoding);
    REQUIRE(encoding->arguments.size() ==
            (c.name == "secondary-encoding" ? 2u : 1u));
    CHECK(bdf::argument(encoding, 0) ==
          (c.name == "secondary-encoding" ? "-1" : "65"));
    REQUIRE(c.name != "secondary-encoding" ||
            bdf::argument(encoding, 1) == "65");
    const auto rawAtom = c.name == "atom-spaces"   ? "unquoted family name"
                         : c.name == "atom-quotes" ? "\"a\"\"b\""
                                                   : "\"Demo\"";
    REQUIRE(properties->properties.size() ==
            (c.name == "property-punctuation" ? 4u : 3u));
    CHECK(properties->properties[2]->name == "FAMILY_NAME");
    CHECK(properties->properties[2]->value == rawAtom);
    std::vector<std::string_view> expectedRows{"80", "40"};
    if (c.name == "bpp2" || c.name == "wide-nine")
      expectedRows = {"8080", "4040"};
    if (c.name == "bpp4") expectedRows = {"12345678", "9ABCDEF0"};
    if (c.name == "zero-height") expectedRows.clear();
    if (c.name == "short-bitmap") expectedRows = {"80"};
    if (c.name == "short-row") expectedRows = {"8", "4"};
    if (c.name == "long-row") expectedRows = {"80AA", "40BB"};
    if (c.name == "nonhex-row") expectedRows = {"G0", "40"};
    const auto* bitmap = bdf::bitmap(*glyph);
    REQUIRE(bitmap);
    REQUIRE(bitmap->rows.size() == expectedRows.size());
    for (std::size_t i = 0; i < expectedRows.size(); ++i)
      CHECK(bitmap->rows[i] == expectedRows[i]);
    REQUIRE(
        c.name != "properties-overflow" ||
        (properties->count.size() == 45 &&
         properties->count.find_first_not_of('9') == properties->count.npos));
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    REQUIRE(validation.diagnostics.size() == (c.error.empty() ? 0u : 1u));
    REQUIRE(c.error.empty() ||
            (validation.diagnostics[0].code == c.error &&
             validation.diagnostics[0].range.begin <
                 validation.diagnostics[0].range.end &&
             validation.diagnostics[0].range.end <= source.size()));
    bool owned = font->parent == nullptr;
    std::unordered_set<const cursiv::AstNode*> seen;
    auto walk = [&](auto&& self, const cursiv::AstNode& n) {
      if (!seen.insert(&n).second) {
        owned = false;
        return;
      }
      language.language.astReflection->visitProperties(
          n, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &n &&
                     result.cst().contains(n.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *font);
    REQUIRE(owned);
    CHECK(seen.size() == result.nodes().size());
  }

  CHECK(native == 19);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bdf_native_test");
}
