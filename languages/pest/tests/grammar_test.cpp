// The grammar's own corpus: every document under example/ parses clean, with
// no diagnostics and a Document root.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "native_regressions.hpp"
#include "pest/CoreServices.hpp"
#include "pest/ast.hpp"

namespace {

namespace fs = std::filesystem;

void the_examples_parse() {
  const auto language = cursiv::createLanguage<pest::PestCoreServices,
                                               pest::PestSharedCoreServices,
                                               pest::install_core_module>();

  std::vector<fs::path> examples;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.path().extension() == ".pest") examples.push_back(entry.path());
  CHECK(!examples.empty());

  for (const fs::path& path : examples) {
    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<pest::ast::Document>();
    REQUIRE(root != nullptr);
    const auto& doc = *root;
    CHECK(!doc.rules.empty());
  }

  // features.pest: tests/, not example/ (this port's own document). Its
  // `mixed` rule reads `"a"* ~ "b"? | &"b"+ ~ "a"` back as two Sequence
  // alternatives -- sequence bound tighter than choice, not left flat.
  {
    const std::string text = cursiv::test::readFile(
        (fs::path(CURSIV_TEST_DIR) / "features.pest").string());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const doc =
        result.value != nullptr &&
                result.value->type == &cursiv::kAstTypeTag<pest::ast::Document>
            ? static_cast<const pest::ast::Document*>(result.value)
            : nullptr;
    const pest::ast::RuleDecl* mixed = nullptr;
    if (doc != nullptr)
      for (pest::ast::RuleDecl* const r : doc->rules)
        if (r != nullptr && r->name == "mixed") mixed = r;
    CHECK(mixed != nullptr);
    const pest::ast::Expression* const expr =
        mixed != nullptr ? mixed->expression : nullptr;
    CHECK(expr != nullptr && expr->alternatives.size() == 2);
    if (expr != nullptr && expr->alternatives.size() == 2) {
      CHECK(expr->alternatives[0]->terms.size() == 2);
      CHECK(expr->alternatives[1]->terms.size() == 2);
      CHECK(!expr->alternatives[1]->terms.empty() &&
            !expr->alternatives[1]->terms[0]->prefixes.empty() &&
            expr->alternatives[1]->terms[0]->prefixes[0] ==
                pest::ast::PrefixOp::positive_predicate);
    }
  }

  // The built-in rules come with the workspace.
  language.shared->workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  native_regressions(language.language);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("pest_grammar_test");
}
