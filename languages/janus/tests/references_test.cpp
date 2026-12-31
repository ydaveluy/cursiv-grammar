// How CALL and UNCALL link, and what the editor makes of those links.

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
#include "janus/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<janus::JanusServices, janus::JanusSharedServices>
      language = cursiv::createLspLanguage<
          janus::JanusServices, janus::JanusSharedServices,
          janus::install_core_module, janus::install_lsp_module>();
  const janus::JanusServices& services = language.language;
  const janus::JanusSharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Procedure named '" +
         std::string(name) + "'.";
}

void names_link() {
  const World world;
  ct::expectGoToDefinition(
      world.services,
      {.text = "PROCEDURE <|fill|> PROCEDURE main CALL <|>fill"});
  ct::expectGoToDefinition(
      world.services,
      {.text = "PROCEDURE main UNCALL <|>fill PROCEDURE <|fill|>"});
  ct::expectFindReferences(
      world.services,
      {.text =
           "PROCEDURE <|<|>fill|> PROCEDURE main CALL <|fill|> UNCALL <|FILL|>",
       .includeDeclaration = true});
  ct::expectRename(
      world.services,
      {.text = "PROCEDURE <|fill|> PROCEDURE main CALL <|<|>fill|>",
       .newName = "drain"});
}

void an_unknown_name_is_an_error() {
  const World world;
  const auto result =
      ct::validationHelper(world.services, "PROCEDURE main CALL fill");
  ct::expectError(result, unresolved("FILL"));
  CHECK(result.diagnostics.size() == 1);
}

void another_file_stays_out() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.janus", "x\nPROCEDURE fill\n  x += 1\n"}},
              cursiv::kNoCancel, {.validation = true});
  files.parse({{"file:///two.janus", "PROCEDURE main\n  CALL fill\n"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.janus").document,
                  {.message = unresolved("FILL")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "PROCEDURE main CALL <|>",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "MAIN"));
            CHECK(!ct::offers(list, "FILL"));
          }});
}

void the_examples_link() {
  const World world;
  for (const char* const name : {"/example1.janus", "/toolbox.janus"})
    CHECK(ct::validationHelper(
              world.services,
              ct::readFile(std::string(CURSIV_EXAMPLE_DIR) + name))
              .diagnostics.empty());
}

}  // namespace

int main() {
  ct::countExpectations();
  names_link();
  an_unknown_name_is_an_error();
  another_file_stays_out();
  the_examples_link();
  return ct::report("janus_references_test");
}
