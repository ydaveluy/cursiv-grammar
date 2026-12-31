// How operation numbers and file letters link, and what the editor makes of
// those links.

#include <algorithm>
#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "flowmatic/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

using Language = cursiv::CoreLanguage<flowmatic::FlowmaticServices,
                                      flowmatic::FlowmaticSharedServices>;

std::string unresolved(std::string_view type, std::string_view name) {
  return "Could not resolve reference to " + std::string(type) + " named '" +
         std::string(name) + "'.";
}

void each_use_links_to_its_declaration(const Language& language) {
  // Every statement that names a file.
  ct::expectFindReferences(
      language.language,
      {.text =
           "(0) INPUT X FILE-<|A|> ; OUTPUT Y FILE-B ; HSP <|A|> .\n"
           "(1) READ-ITEM <|<|>a|> ; WRITE-ITEM <|A|> ; REWIND <|A|> ;\n"
           "    PRINT-ITEM <|A|> ; TRANSFER <|A|> TO <|A|> .\n"
           "(2) COMPARE F (<|A|>) WITH G (<|A|>) ; TEST F (<|A|>) AGAINST 1 ;\n"
           "    MOVE F (<|A|>) TO G (<|A|>) ; CLOSE-OUT FILES <|A|> .\n",
       .includeDeclaration = true});
  // Every statement that names an operation; `010` is operation 10.
  ct::expectFindReferences(
      language.language,
      {.text =
           "(<|<|>10|>) JUMP TO OPERATION <|010|> .\n"
           "(2) IF EQUAL GO TO OPERATION <|10|> ; OTHERWISE GO TO OPERATION "
           "<|10|> ;\n    SET OPERATION <|10|> TO GO TO OPERATION <|10|> ;\n"
           "    EXECUTE OPERATION <|10|> THROUGH OPERATION <|10|> .\n",
       .includeDeclaration = true});
  ct::expectGoToDefinition(
      language.language,
      {.text = "(0) OUTPUT Y FILE-<|B|> .\n(1) WRITE-ITEM <|>b .\n"});
  ct::expectRename(
      language.language,
      {.text = "(<|1<|>|>) JUMP TO OPERATION <|1|> .\n", .newName = "7"});
  // The `FILE-` of the declaration stays.
  ct::expectRename(
      language.language,
      {.text = "(0) OUTPUT Y FILE-<|B|> .\n(1) WRITE-ITEM <|<|>b|> .\n",
       .newName = "C"});
}

void a_missing_name_is_an_error(const Language& language) {
  const auto result = ct::validationHelper(
      language.language, "(1) READ-ITEM Q ; JUMP TO OPERATION 9 ; HSP Z .\n");
  REQUIRE(result.diagnostics.size() == 3);
  CHECK(result.diagnostics[0].message == unresolved("FileBinding", "Q"));
  CHECK(result.diagnostics[1].message == unresolved("Line", "9"));
  CHECK(result.diagnostics[2].message == unresolved("FileBinding", "Z"));
  CHECK(result.diagnostics[1].severity == cursiv::DiagnosticSeverity::Error);
  // The working storage is declared by no file.
  CHECK(ct::validationHelper(language.language, "(1) MOVE F (W) TO G (w) .\n")
            .diagnostics.empty());
}

void completion_offers_the_names_of_the_file(const Language& language) {
  ct::TestWorkspace files(*language.shared);
  files.parse({{"file:///other.flowmatic", "(5) OUTPUT Y FILE-Z .\n"}},
              cursiv::kNoCancel);
  ct::expectCompletion(
      language.language,
      ct::ExpectedCompletionCallback{
          .text = "(0) OUTPUT Y FILE-B .\n(1) WRITE-ITEM <|> .\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "B"));
            CHECK(!ct::offers(list, "Z"));
          }});
  files.parse({{"file:///two.flowmatic", "(1) JUMP TO OPERATION 5 .\n"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.flowmatic").document,
                  {.message = unresolved("Line", "5")});
}

// payroll.flowmatic has arithmetic errors of its own, which are not links.
void the_examples_link(const Language& language) {
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        language.language, ct::readFile(entry.path().string()));
    CHECK(std::ranges::none_of(result.diagnostics, [](const auto& d) {
      return cursiv::dataCode(d) == cursiv::kLinkingError;
    }));
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  const auto language = cursiv::createLspLanguage<
      flowmatic::FlowmaticServices, flowmatic::FlowmaticSharedServices,
      flowmatic::install_core_module, flowmatic::install_lsp_module>();
  each_use_links_to_its_declaration(language);
  a_missing_name_is_an_error(language);
  completion_offers_the_names_of_the_file(language);
  the_examples_link(language);
  return ct::report("flowmatic_references_test");
}
