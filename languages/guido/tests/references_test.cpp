// How a variable links to its declaration, and what the editor makes of those
// links.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/navigation/RenameProvider.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/WorkspaceManager.hpp"
#include "guido/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<guido::GuidoServices, guido::GuidoSharedServices>
      language = cursiv::createLspLanguage<
          guido::GuidoServices, guido::GuidoSharedServices,
          guido::install_core_module, guido::install_lsp_module>();
  const guido::GuidoServices& services = language.language;
  const guido::GuidoSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unknown(const std::string& name) {
  return "Could not resolve reference to VariableDecl named '" + name + "'.";
}

void a_variable_links_to_its_last_declaration() {
  const World world;
  for (const auto* const text : {
           "<|$m|>=\"c d\"; [<|>$m]",
           "<|$n|>=2; [\\staff<<|>$n> c]",
           "<|$n|>=.5; [\\tempo<value=<|>$n> (c <|>$n)]",
           "$n=1; <|$n|>=2; [<|>$n]",
       })
    ct::expectGoToDefinition(world.services, {.text = text});
}

void references_and_rename_reach_every_use() {
  const World world;
  ct::expectFindReferences(
      world.services, {.text = "<|$m|>=1; {[<|$<|>m|> \\t<<|$m|>>], [<|$m|>]}",
                       .includeDeclaration = true});
  ct::expectRename(world.services, {.text = "<|$m|>=1; [<|$<|>m|> \\t<<|$m|>>]",
                                    .newName = "$tune"});
}

// GuidoLib reads a string variable where it is used.
void rename_reaches_the_strings_of_variables() {
  const World world;
  const auto document = ct::parseHelper(
      world.services, "$b=\"f g\"; $bb=1; $s=\"a $b $bb $b\"; [$b $s]");
  const auto edit = world.services.renameProvider->rename(
      *document, {.line = 0, .character = 0}, "$motif", cursiv::kNoCancel);
  REQUIRE(edit && edit->changes);
  const auto& edits = edit->changes->at(document->uri);
  REQUIRE(edits.size() == 3);
  CHECK(edits[1].newText == "\"a $motif $bb $motif\"");
  // A string means the last declaration of a name.
  ct::expectRename(world.services, {.text = "<|$<|>b|>=1; $b=2; $s=\"$b\"; []",
                                    .newName = "$motif"});
}

void an_unknown_variable_is_an_error() {
  const World world;
  for (const auto* const text : {"[$gone]", "[\\t<$gone>]", "$GONE=1; [$gone]"})
    ct::expectError(ct::validationHelper(world.services, text),
                    unknown("$gone"));
}

void completion_offers_the_variables_of_the_file() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///other.gmn", "$elsewhere=1; []"}}, cursiv::kNoCancel);
  files.parse({{"file:///use.gmn", "[$elsewhere]"}}, cursiv::kNoCancel,
              {.validation = true});
  ct::expectIssue(*files.at("file:///use.gmn").document,
                  {.message = unknown("$elsewhere")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "$mine=1; [<|>]",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "$mine"));
            CHECK(!ct::offers(list, "$elsewhere"));
          }});
}

void the_examples_link() {
  const World world;
  for (const auto* const directory : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(directory)) {
      if (entry.path().extension() != ".gmn") continue;
      const auto document =
          ct::parseHelper(world.services, ct::readFile(entry.path().string()));
      CHECK(!document->hasLinkingErrors());
    }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_variable_links_to_its_last_declaration();
  references_and_rename_reach_every_use();
  rename_reaches_the_strings_of_variables();
  an_unknown_variable_is_an_error();
  completion_offers_the_variables_of_the_file();
  the_examples_link();
  return ct::report("guido_references_test");
}
