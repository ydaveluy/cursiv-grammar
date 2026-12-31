// How revision numbers link to the delta that declares them, and what the
// editor makes of those links.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "rcs/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

using Language = cursiv::CoreLanguage<rcs::RcsServices, rcs::RcsSharedServices>;

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Delta named '" + std::string(name) +
         "'.";
}

// A file with the given admin revisions, deltas `1.2` and `1.1`, and the given
// delta texts.
std::string file(std::string_view head, std::string_view lock,
                 std::string_view next, std::string_view branch,
                 std::string_view text) {
  return "head " + std::string(head) +
         ";\naccess;\nsymbols t:9.9;\nlocks a:" + std::string(lock) +
         ";\n1.2\ndate 1.1; author a; state Exp;\nbranches " +
         std::string(branch) + ";\nnext " + std::string(next) +
         ";\n1.1\ndate 1.1; author a; state Exp;\nbranches;\nnext;\n"
         "desc\n@@\n1.2\nlog @@ text @@\n" +
         std::string(text) + "\nlog @@ text @@\n";
}

void each_use_links_to_its_delta(const Language& language) {
  ct::expectFindReferences(
      language.language,
      {.text = file("<|1.1|>", "<|1.1|>", "<|<|>1.1|>", "<|1.1|>", "<|1.1|>"),
       .includeDeclaration = false});
  ct::expectGoToDefinition(
      language.language,
      {.text = "head <|>1.1; access; symbols; locks;\n<|1.1|>\n"
               "date 1.1; author a; state Exp;\nbranches; next;\n"
               "desc @@\n1.1 log @@ text @@\n"});
  // A revision number is its place in the tree, so it is not renamed.
  CHECK(!language.language.renameProvider);
}

void a_missing_revision_is_reported_where_it_is(const Language& language) {
  struct Case {
    std::string text;
    cursiv::DiagnosticSeverity severity;
  };
  using enum cursiv::DiagnosticSeverity;
  for (const Case& c : {Case{file("7.7", "1.1", "1.1", "", "1.1"), Error},
                        Case{file("1.2", "7.7", "1.1", "", "1.1"), Warning},
                        Case{file("1.2", "1.1", "7.7", "", "1.1"), Error},
                        Case{file("1.2", "1.1", "1.1", "7.7", "1.1"), Error}}) {
    const auto result = ct::validationHelper(language.language, c.text);
    REQUIRE(result.diagnostics.size() == 1);
    CHECK(result.diagnostics[0].message == unresolved("7.7"));
    CHECK(result.diagnostics[0].severity == c.severity);
  }
  // A delta text of no delta also leaves `1.1` without a text.
  const auto result = ct::validationHelper(
      language.language, file("1.2", "1.1", "1.1", "", "7.7"));
  REQUIRE(result.diagnostics.size() == 2);
  CHECK(result.diagnostics[0].message == unresolved("7.7") ||
        result.diagnostics[1].message == unresolved("7.7"));
  // Unset revisions link to nothing.
  CHECK(ct::validationHelper(language.language,
                             "head; access; symbols; locks; desc @@")
            .diagnostics.empty());
}

void completion_offers_the_revisions_of_the_file(const Language& language) {
  ct::TestWorkspace files(*language.shared);
  files.parse({{"file:///other.rcs",
                "head; access; symbols; locks; 3.3 date 1.1; author a; "
                "state Exp; branches; next; desc @@ 3.3 log @@ text @@"}},
              cursiv::kNoCancel);
  ct::expectCompletion(
      language.language,
      ct::ExpectedCompletionCallback{
          .text = "head <|>; access; symbols; locks;\n1.1\n"
                  "date 1.1; author a; state Exp;\nbranches; next;\n"
                  "desc @@\n1.1 log @@ text @@\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "1.1"));
            CHECK(!ct::offers(list, "3.3"));
          }});
  files.parse(
      {{"file:///two.rcs", "head 3.3; access; symbols; locks; desc @@"}},
      cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.rcs").document,
                  {.message = unresolved("3.3")});
}

void the_example_links(const Language& language) {
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        language.language, ct::readFile(entry.path().string()));
    CHECK(result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  const auto language =
      cursiv::createLspLanguage<rcs::RcsServices, rcs::RcsSharedServices,
                                rcs::install_core_module,
                                rcs::install_lsp_module>();
  each_use_links_to_its_delta(language);
  a_missing_revision_is_reported_where_it_is(language);
  completion_offers_the_revisions_of_the_file(language);
  the_example_links(language);
  return ct::report("rcs_references_test");
}
