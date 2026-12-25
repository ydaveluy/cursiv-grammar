
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "native_followup.hpp"
#include "ruleworks/CoreServices.hpp"
#include "ruleworks/ast.hpp"
// The smoke test of the language: build the container the way a workspace
// does, read every example and the coverage document, and check the trees.

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <variant>

#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

const ruleworks::ast::Program* as_program(const cursiv::ParseResult& result) {
  const cursiv::AstNode* const root = result.value;
  if (root == nullptr ||
      root->type != &cursiv::kAstTypeTag<ruleworks::ast::Program>)
    return nullptr;
  return static_cast<const ruleworks::ast::Program*>(root);
}

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<ruleworks::RuleworksCoreServices,
                             ruleworks::RuleworksSharedCoreServices,
                             ruleworks::install_core_module>();
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "(entry-block main)\n(on-entry (write "
                                   "(integer 1 2)))\n(end-block main)");
  }
  {
    auto doc = language.shared->documentFactory->fromString(
        "(entry-block main)\n(on-entry (write (integer 1 2)))\n(end-block "
        "main)",
        "file:///audit.rul", cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<ruleworks::RuleworksCoreServices,
                             ruleworks::RuleworksSharedCoreServices,
                             ruleworks::install_core_module>();

  native_followup::run(language);

  const char* const examples[] = {
      CURSIV_EXAMPLE_DIR "/advent.rul",
      CURSIV_EXAMPLE_DIR "/count.rul",
      CURSIV_EXAMPLE_DIR "/tourney.rul",
  };

  // Keep every document's text alive for the whole run: every string_view in
  // a tree points into it, so a buffer that dies while its tree is still
  // read leaves every field reading freed memory.
  std::string texts[std::size(examples)];
  cursiv::ParseResult results[std::size(examples)];

  for (std::size_t i = 0; i < std::size(examples); ++i) {
    texts[i] = cursiv::test::readFile(examples[i]);
    CHECK(!texts[i].empty());

    results[i] = cursiv::test::expectCleanParse(*language.language.parser,
                                                texts[i], examples[i]);
    CHECK(as_program(results[i]) != nullptr);
  }

  // count.rul: read real field values back out of the tree, not just its
  // shape -- an entry-block name, an object-class name, a rule name and one
  // of its make actions.
  const auto* const program = as_program(results[1]);
  REQUIRE(program != nullptr);
  const auto& count = *program;
  bool sawIterator = false;
  bool sawIncrementRule = false;
  for (const ruleworks::ast::ProgramConstruct* const construct :
       count.constructs) {
    for (const auto& line : construct->lines) {
      if (const auto* const* entry =
              std::get_if<ruleworks::ast::EntryBlock*>(&line)) {
        CHECK((*entry)->name == "main");
      } else if (const auto* const* objectClass =
                     std::get_if<ruleworks::ast::ObjectClassDecl*>(&line)) {
        if ((*objectClass)->name == "iterator") sawIterator = true;
      } else if (const auto* const* rule =
                     std::get_if<ruleworks::ast::Rule*>(&line)) {
        if ((*rule)->name == "increment-rule") {
          sawIncrementRule = true;
          REQUIRE(!(*rule)->actions.empty());
        }
      }
    }
  }
  REQUIRE(sawIterator);
  REQUIRE(sawIncrementRule);

  // The coverage document: constructs the corpus never reaches (method,
  // generic-method, external-routine, catch, sql-* actions, ce_disjunction,
  // neg_ce, and SQL actions). Lives under tests/, not example/:
  // it is not part of the upstream corpus.

  const std::string coverageText =
      cursiv::test::readFile(CURSIV_TEST_DIR "/coverage.rul");
  CHECK(!coverageText.empty());

  const cursiv::ParseResult coverage =
      cursiv::test::expectCleanParse(*language.language.parser, coverageText);

  REQUIRE(as_program(coverage) != nullptr);

  // A duplicate attribute is invalid and must be caught by the validator,
  // not merely accepted by the parser -- parse diagnostics alone would not
  // see it, so this runs the validation pass.
  const cursiv::test::ValidationResult duplicate =
      cursiv::test::validationHelper(language.language,
                                     "(object-class dup ^a ^a)\n");
  CHECK(!duplicate.diagnostics.empty());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("ruleworks_grammar_test");
}
