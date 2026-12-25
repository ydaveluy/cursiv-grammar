#include "audit_regressions.hpp"
#include "native_followup_cases.hpp"
// The smoke test of the language: every file of `example/` parses clean
// (no recovery, no diagnostics), and one document's fields hold what it
// declares.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "z/CoreServices.hpp"
#include "z/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<z::ZCoreServices, z::ZSharedCoreServices,
                             z::install_core_module>();
  native_followup::run(language.language);

  std::vector<std::filesystem::path> examples;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR))
    if (entry.is_regular_file() && entry.path().extension() == ".zed")
      examples.push_back(entry.path());
  REQUIRE(!examples.empty());

  for (const std::filesystem::path& path : examples) {
    const std::string text = cursiv::test::readFile(path.string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<z::ast::Specification>();
    CHECK(root != nullptr);
  }

  // Constructs no example in `example/` reaches: `lambda`/`mu`/`theta`,
  // unique existence, binding extension, a generic schema/axiomatic/
  // horizontal/conjecture paragraph, an operator template paragraph.
  const std::filesystem::path coveragePath =
      std::filesystem::path(CURSIV_TEST_DIR) / "coverage.zed";
  const std::string coverageText =
      cursiv::test::readFile(coveragePath.string());
  const cursiv::ParseResult coverageResult =
      cursiv::test::expectCleanParse(*language.language.parser, coverageText,
                                     coveragePath.filename().string());

  REQUIRE(coverageResult.value->type ==
          &cursiv::kAstTypeTag<z::ast::Specification>);

  // ss.zed: one section, `ss`, with `ds` as a parent, and eight paragraphs
  // in its body -- a value a converter could silently get wrong is not
  // caught by the structural checks above.
  const std::string ssText = cursiv::test::readFile(
      (std::filesystem::path(CURSIV_EXAMPLE_DIR) / "ss.zed").string());
  const cursiv::ParseResult ssResult =
      language.language.parser->parse(ssText, cursiv::kNoCancel);
  const auto& spec = *static_cast<const z::ast::Specification*>(ssResult.value);
  REQUIRE(spec.items.size() == 1);
  REQUIRE(spec.items[0]->type == &cursiv::kAstTypeTag<z::ast::Section>);
  const auto& section = *static_cast<const z::ast::Section*>(spec.items[0]);
  CHECK(section.name == "ss");
  REQUIRE(section.parents.size() == 1);
  CHECK(section.parents[0] == "ds");
  REQUIRE(section.body.size() == 8);
  REQUIRE(section.body[0]->type == &cursiv::kAstTypeTag<z::ast::HorizontalDef>);
  const auto& fid = *static_cast<const z::ast::HorizontalDef*>(section.body[0]);
  CHECK(fid.name == "FID");

  // Propositional connective precedence (Spivey, "The Z Notation: A
  // Reference Manual", 3.7 Predicates): decreasing binding power
  // ¬ > ∧ > ∨ > ⇒ > ⇔, and "⇒ associates to the right, [while] the other
  // binary ones associate to the left" -- so `a ⇒ b ⇒ c` is `a ⇒ (b ⇒ c)`.
  const std::string precText = "─ section prec └\n\n─ ⊢? a ⇒ b ⇒ c └\n";
  const cursiv::ParseResult precResult =
      cursiv::test::expectCleanParse(*language.language.parser, precText);

  const auto& precSpec =
      *static_cast<const z::ast::Specification*>(precResult.value);
  const auto& precSection =
      *static_cast<const z::ast::Section*>(precSpec.items[0]);
  REQUIRE(precSection.body.size() == 1);
  REQUIRE(precSection.body[0]->type ==
          &cursiv::kAstTypeTag<z::ast::Conjecture>);
  const auto& conjecture =
      *static_cast<const z::ast::Conjecture*>(precSection.body[0]);
  REQUIRE(conjecture.value->type == &cursiv::kAstTypeTag<z::ast::Infix>);
  const auto& outer = *static_cast<const z::ast::Infix*>(conjecture.value);
  CHECK(outer.op == "⇒");
  REQUIRE(outer.right->type == &cursiv::kAstTypeTag<z::ast::Infix>);
  CHECK(static_cast<const z::ast::Infix*>(outer.right)->op == "⇒");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("z_grammar_test");
}
