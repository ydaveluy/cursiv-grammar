// How rule names link to the rules of a grammar and the files it includes, and
// what the editor makes of those links.

#include <filesystem>
#include <string>
#include <string_view>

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
#include "cursiv/workspace/WorkspaceManager.hpp"
#include "pegen/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<pegen::PegenServices, pegen::PegenSharedServices>
      language = cursiv::createLspLanguage<
          pegen::PegenServices, pegen::PegenSharedServices,
          pegen::install_core_module, pegen::install_lsp_module>();
  const pegen::PegenServices& services = language.language;
  const pegen::PegenSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Rule named '" + std::string(name) +
         "'.";
}

void a_name_links_to_its_rule() {
  const World world;
  ct::expectGoToDefinition(
      world.services,
      {.text = "a: b.<|>bee+ (x=a<|>tom | b)\nb: ','\n<|bee|>: NAME\n"
               "<|atom|>: NUMBER\n"});
  ct::expectFindReferences(
      world.services,
      {.text = "<|term|>: <|<|>term|> '+' &<|term|> | !term_ <|term|>?\n"
               "term_: NAME\n",
       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "a: <|te<|>rm|>* b=','.<|term|>+ 'term'\n"
                            "<|term|>: NAME\n",
                    .newName = "factor"});
}

void an_unknown_rule_is_an_error() {
  const World world;
  const auto result =
      ct::validationHelper(world.services, "start: missing start\n");
  ct::expectError(result, unresolved("missing"), {.offset = 7, .length = 7});
  CHECK(result.diagnostics.size() == 1);
  CHECK(ct::validationHelper(world.services,
                             "start: NAME NUMBER STRING NEWLINE INDENT DEDENT "
                             "ENDMARKER TYPE_COMMENT SOFT_KEYWORD ASYNC "
                             "COALESCE\n")
            .diagnostics.empty());
}

void a_file_ignores_the_rules_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.gram", "digit: NUMBER\n"},
               {"file:///two.gram", "start: digit\n"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.gram").document,
                  {.message = unresolved("digit")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "a: <|>\nterm: NAME\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "term"));
            CHECK(!ct::offers(list, "digit"));
          }});
}

void an_included_file_shares_the_rules() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///root.gram",
                "@include \"part.gram\"\nstart: <|use>part\n"
                "<|term:term|>: NAME\n"},
               {"file:///part.gram", "<|use:part|>: <|term>term\n"}},
              cursiv::kNoCancel, {.validation = true});
  files.expectDefinition("file:///root.gram", "use", cursiv::kNoCancel);
  files.expectDefinition("file:///part.gram", "term", cursiv::kNoCancel);
  for (const auto* const uri : {"file:///root.gram", "file:///part.gram"})
    CHECK(files.at(uri).document->diagnostics.empty());
  files.rename("file:///part.gram", "term", "atom", cursiv::kNoCancel);
  CHECK(files.at("file:///root.gram").document->textDocument().getText() ==
        "@include \"part.gram\"\nstart: part\natom: NAME\n");
}

// A rule may come from a file that is not at hand.
void a_part_of_a_grammar_reports_no_rule() {
  const World world;
  for (const auto* const text :
       {"a: missing\n", "@include \"other.gram\"\nstart: missing\n"})
    CHECK(ct::validationHelper(world.services, text).diagnostics.empty());
  CHECK(ct::validationHelper(world.services, "@trailer ''\na: missing\n")
            .diagnostics.size() == 1);
}

void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    CHECK(result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_its_rule();
  an_unknown_rule_is_an_error();
  a_file_ignores_the_rules_of_other_files();
  an_included_file_shares_the_rules();
  a_part_of_a_grammar_reports_no_rule();
  the_examples_link();
  return ct::report("pegen_references_test");
}
