// The smoke test of the language: every document under example/ parses
// clean -- no repair, no diagnostic -- and builds a Molecule root.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "molecule/CoreServices.hpp"
#include "molecule/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<molecule::MoleculeCoreServices,
                             molecule::MoleculeSharedCoreServices,
                             molecule::install_core_module>();

  {
    const auto parse = cursiv::test::expectCleanParse(*language.language.parser,
                                                      "CuSO4 · 5H2O");
    const auto* formula = parse.valueAs<molecule::ast::Molecule>();

    REQUIRE(formula);
    REQUIRE(formula->parts.size() == 2);
    const auto* water = formula->parts[1];
    REQUIRE(water);
    CHECK(water->parent == formula);
    CHECK(water->multiplier == 5);
    REQUIRE(water->structures.size() == 2);
    REQUIRE(water->structures[0]->count == 2);
    REQUIRE(!water->structures[1]->count);
    CHECK(water->structures[0]->parent == water);
    const auto* hydrogen =
        cursiv::ast_cast<molecule::ast::Element>(water->structures[0]->symbol);
    const auto* oxygen =
        cursiv::ast_cast<molecule::ast::Element>(water->structures[1]->symbol);
    REQUIRE(hydrogen);
    CHECK(hydrogen->name == "H");
    REQUIRE(oxygen);
    CHECK(oxygen->name == "O");
  }
  for (const auto* source : {"K4[Fe(CN)6]", "8H2S·46H2O", "Og", "C60"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  for (const auto* source : {"H0", "0H2O", "CuSO4·0H2O", "(OH)0"}) {
    auto document = language.shared->documentFactory->fromString(
        source, "file:///native.mol", cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    REQUIRE(document->parseResult.accepted);
    REQUIRE(!document->parseResult.cst().recovered());
    CHECK(document->parseResult.diagnostics.empty());
    CHECK(diagnostics.size() == 1);
  }

  int count = 0;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (entry.path().extension() != ".mol") continue;
    ++count;

    const std::string text = cursiv::test::readFile(entry.path().string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const auto* const root = result.valueAs<molecule::ast::Molecule>();
    CHECK(root != nullptr);
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("molecule_grammar_test");
}
