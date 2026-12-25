

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "pdn/CoreServices.hpp"
#include "pdn/ast.hpp"
// The smoke test of the language: every file in example/ parses clean and
// builds a Game.

#include <sstream>
#include <string>
#include <vector>

#include "audit_regressions.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

std::vector<std::string> split(const std::string& s, char sep) {
  std::vector<std::string> parts;
  std::stringstream ss(s);
  std::string item;
  while (std::getline(ss, item, sep))
    if (!item.empty()) parts.push_back(item);
  return parts;
}

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<pdn::PdnCoreServices, pdn::PdnSharedCoreServices,
                             pdn::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "1. 32x23x14 1-0");

    const auto* doc = cursiv::ast_cast<pdn::ast::Document>(r.value);
    const auto* g = doc && !doc->games.empty() ? doc->games[0] : nullptr;
    const auto* ply = g && !g->items.empty()
                          ? cursiv::ast_cast<pdn::ast::Ply>(g->items[0])
                          : nullptr;
    REQUIRE(ply);
    CHECK(ply->notation == "32x23x14");
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<pdn::PdnCoreServices, pdn::PdnSharedCoreServices,
                             pdn::install_core_module>();

  pdn_regressions(language.language);

  std::vector<std::string> paths = split(CURSIV_SAMPLES, ',');
  const std::vector<std::string> testPaths = split(CURSIV_TEST_SAMPLES, ',');
  paths.insert(paths.end(), testPaths.begin(), testPaths.end());

  for (const std::string& path : paths) {
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<pdn::ast::Document>();
    REQUIRE(root != nullptr);

    cursiv::Document document(
        cursiv::TextDocument::create("memory:pdn-example", "pdn", 0, text));
    document.language = &language.language;
    document.parseResult =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    if (path.ends_with("/example1.pdn")) {
      CHECK(diagnostics.size() == 1 && diagnostics[0].code &&
            *diagnostics[0].code == "pdn.results");
    } else {
      CHECK(diagnostics.empty());
    }
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("pdn_grammar_test");
}
