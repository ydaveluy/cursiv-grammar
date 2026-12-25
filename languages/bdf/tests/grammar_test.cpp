// The smoke test of the language: every document under example/ parses clean
// and builds the tree it declares.

#include <filesystem>
#include <string>

#include "bdf/CoreServices.hpp"
#include "bdf/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<bdf::BdfCoreServices, bdf::BdfSharedCoreServices,
                             bdf::install_core_module>();

  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    const std::string path = entry.path().string();

    const std::string text = cursiv::test::readFile(entry.path().string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const auto* const root = result.valueAs<bdf::ast::Font>();
    CHECK(root != nullptr);
  }

  {
    const std::string source =
        "STARTFONT 2.2\nFONT vertical\nSIZE 8 75 75\n"
        "FONTBOUNDINGBOX 8 1 0 0\nCONTENTVERSION 3\nMETRICSSET 1\n"
        "SWIDTH1 0 -1000.25\nDWIDTH1 0 -8\nVVECTOR 4 8\nCHARS 1\n"
        "STARTCHAR a\nENCODING -1 65\nSWIDTH1 0 -999.5\n"
        "DWIDTH1 0 -7\nVVECTOR +3 +7\nBBX 8 1 0 "
        "0\nBITMAP\n80\nENDCHAR\nENDFONT\n";
    auto document = language.shared->documentFactory->fromString(
        source, "file:///vertical.bdf", cursiv::kNoCancel);
    const auto& result = document->parseResult;
    const auto* font = result.valueAs<bdf::ast::Font>();
    REQUIRE(result.accepted);
    REQUIRE(!result.cst().recovered());
    CHECK(result.diagnostics.empty());
    REQUIRE(font);
    bool global_width = false, glyph_width = false;
    for (const auto& part : font->parts) {
      if (const auto* line = std::get_if<bdf::ast::Directive*>(&part))
        global_width |= (*line)->keyword == "SWIDTH1" &&
                        (*line)->arguments.size() == 2 &&
                        (*line)->arguments[1] == "-1000.25";
      if (const auto* glyph = std::get_if<bdf::ast::Char*>(&part))
        for (const auto& glyph_part : (*glyph)->parts) {
          if (const auto* line = std::get_if<bdf::ast::Directive*>(&glyph_part))
            glyph_width |= (*line)->keyword == "SWIDTH1" &&
                           (*line)->arguments.size() == 2 &&
                           (*line)->arguments[1] == "-999.5";
        }
    }
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    REQUIRE(global_width);
    REQUIRE(glyph_width);
    CHECK(diagnostics.empty());
  }

  {
    auto document = language.shared->documentFactory->fromString(
        "STARTFONT 2.2\nFONT missing\nSIZE 8 75 75\nFONTBOUNDINGBOX 8 1 0 0\n"
        "METRICSSET 1\nCHARS 1\nSTARTCHAR a\nENCODING 65\nBBX 8 1 0 0\n"
        "BITMAP\n80\nENDCHAR\nENDFONT\n",
        "file:///missing-metrics.bdf", cursiv::kNoCancel);
    REQUIRE(document->parseResult.accepted);
    REQUIRE(!document->parseResult.cst().recovered());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    std::size_t missing = 0;
    for (const auto& diagnostic : diagnostics)
      missing += diagnostic.code && *diagnostic.code == "bdf.required-metric";
    CHECK(missing == 3);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bdf_grammar_test");
}
