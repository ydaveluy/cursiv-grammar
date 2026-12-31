// How the names of a value link to the `@string` that defines them, and what
// the editor makes of those links.

#include <filesystem>
#include <string>

#include "bibtex/LspModule.hpp"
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

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<bibtex::BibtexServices, bibtex::BibtexSharedServices>
      language = cursiv::createLspLanguage<
          bibtex::BibtexServices, bibtex::BibtexSharedServices,
          bibtex::install_core_module, bibtex::install_lsp_module>();
  const bibtex::BibtexServices& services = language.language;
  const bibtex::BibtexSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unknown(const std::string& name) {
  return "Could not resolve reference to StringMacro named '" + name + "'.";
}

void a_name_links_to_the_last_string_above_it() {
  const World world;
  for (const auto* const text : {
           "@string{<|jp|> = {J. Phys.}}\n@article{k, journal = J<|>P}",
           "@string{a = {x}}\n@STRING(<|A|> = {y})\n@misc{k, note = <|>a}",
           "@string{<|a|> = {x}}\n@misc{k, note = <|>a}\n@string{a = {y}}",
           "@string{<|a|> = {x}}\n@string{b = <|>a # {y}}",
           "@string{<|a|> = {x}}\n@preamble{ <|>a }",
           // A file may define a month again.
           "@string{<|jan|> = {Jan.}}\n@misc{k, month = <|>jan}",
       })
    ct::expectGoToDefinition(world.services, {.text = text});
}

void references_and_rename_reach_every_use() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = "@string{<|jp|> = {J}}\n@misc{k, journal = <|j<|>p|> # <|JP|>, "
               "jp = {jp}}\n@string{j = <|jp|>}",
       .includeDeclaration = true});
  ct::expectRename(
      world.services,
      {.text = "@string{<|jp|> = {J}}\n@misc{k, journal = <|J<|>P|>}",
       .newName = "phys"});
}

void an_unknown_name_is_a_warning() {
  const World world;
  for (const auto* const text : {
           "@misc{k, note = nothing}",
           // Defined only below the use.
           "@misc{k, note = nothing}\n@string{nothing = {x}}",
           // A name has no value inside its own definition.
           "@string{nothing = nothing}",
           "@string{nothing = {x}}\n@string{Nothing = nothing}",
       }) {
    const auto result = ct::validationHelper(world.services, text);
    ct::expectWarning(result, unknown("nothing"));
    CHECK(result.diagnostics.size() == 1);
  }
  CHECK(ct::validationHelper(world.services,
                             "@misc{k, month = JAN # dec, journal = cacm}")
            .diagnostics.empty());
  CHECK(ct::validationHelper(world.services, "@string{1a = {x}}")
            .diagnostics.size() == 1);
}

void a_name_the_file_lacks_comes_from_another() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///strings.bib",
                "@misc{a, t = 1}\n@misc{b, t = 2}\n@string{jp = {old}}\n"
                "@string{<|far:jp|> = {J}}\n@string{own = {x}}"},
               {"file:///refs.bib",
                "@string{<|near:own|> = {y}}\n"
                "@misc{k, journal = <|far>jp, note = <|near>own}"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectNoIssues(*files.at("file:///refs.bib").document);
  for (const auto* const label : {"far", "near"})
    files.expectDefinition("file:///refs.bib", label, cursiv::kNoCancel);
}

void completion_offers_the_names_defined_above() {
  const World world;
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "@string{above = {x}}\n@string{own = {y}}\n"
                  "@string{own = <|>}\n@string{below = {z}}",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "above"));
            CHECK(!ct::offers(list, "own"));
            CHECK(!ct::offers(list, "below"));
          }});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "@string{above = {x}}\n@misc{k, note = a<|>}\n"
                  "@string{after = {z}}",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "above"));
            CHECK(!ct::offers(list, "after"));
          }});
}

void the_examples_link() {
  const World world;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    CHECK(result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_the_last_string_above_it();
  references_and_rename_reach_every_use();
  an_unknown_name_is_a_warning();
  a_name_the_file_lacks_comes_from_another();
  completion_offers_the_names_defined_above();
  the_examples_link();
  return ct::report("bibtex_references_test");
}
