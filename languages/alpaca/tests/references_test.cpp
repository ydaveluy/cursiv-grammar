// How states, classes and neighbourhoods link, and what the editor makes of it.

#include <string>
#include <string_view>

#include "alpaca/LspModule.hpp"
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

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<alpaca::AlpacaServices, alpaca::AlpacaSharedServices>
      language = cursiv::createLspLanguage<
          alpaca::AlpacaServices, alpaca::AlpacaSharedServices,
          alpaca::install_core_module, alpaca::install_lsp_module>();
  const alpaca::AlpacaServices& services = language.language;
  const alpaca::AlpacaSharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view kind, std::string_view name) {
  return "Could not resolve reference to " + std::string(kind) + " named '" +
         std::string(name) + "'.";
}

void names_link() {
  const World world;
  ct::expectGoToDefinition(world.services,
                           {.text = "state Dead \" \" to <|>Alive when 1 "
                                    "Dead;\nstate <|Alive|> \"*\"."});
  ct::expectGoToDefinition(
      world.services, {.text = "class <|Living|>;\nstate Cell is <|>Living."});
  ct::expectGoToDefinition(world.services,
                           {.text = "neighbourhood <|Near|> (< >);\nstate Cell "
                                    "to me when 1 in <|>Near Cell."});
  ct::expectFindReferences(
      world.services, {.text = "state <|<|>Cell|> to <|Cell|> when 2 <|Cell|>.",
                       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "class <|Living|>;\nstate Cell is <|<|>Living|>.",
                    .newName = "Alive"});
}

void an_unknown_name_is_an_error() {
  const World world;
  struct Case {
    std::string text, kind, name;
  };
  const Case cases[] = {
      {"state Cell to Gone.", "StateDefn", "Gone"},
      {"state Cell is Living.", "ClassDefn", "Living"},
      {"state Cell to me when 1 in Near Cell.", "NbhdDefn", "Near"},
  };
  for (const Case& c : cases) {
    const auto result = ct::validationHelper(world.services, c.text);
    ct::expectError(result, unresolved(c.kind, c.name));
    CHECK(result.diagnostics.size() == 1);
  }
}

void another_file_stays_out() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.alp",
                "state Gone \"y\";\nclass Living;\nneighbourhood Near (<)."}},
              cursiv::kNoCancel, {.validation = true});
  files.parse(
      {{"file:///two.alp", "state Cell to Gone when 1 in Near is Living."}},
      cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.alp").document,
                  {.message = unresolved("StateDefn", "Gone")});
  ct::expectIssue(*files.at("file:///two.alp").document,
                  {.message = unresolved("ClassDefn", "Living")});
  ct::expectIssue(*files.at("file:///two.alp").document,
                  {.message = unresolved("NbhdDefn", "Near")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "state Cell to <|>.",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "Cell"));
            CHECK(!ct::offers(list, "Gone"));
          }});
}

void the_examples_link() {
  const World world;
  for (const char* const name : {"/conway.alp", "/traffic.alp"})
    // traffic.alp breaks a rule on counts, not on names.
    for (const auto& diagnostic :
         ct::validationHelper(
             world.services,
             ct::readFile(std::string(CURSIV_EXAMPLE_DIR) + name))
             .diagnostics)
      CHECK(!diagnostic.message.starts_with("Could not resolve"));
}

}  // namespace

int main() {
  ct::countExpectations();
  names_link();
  an_unknown_name_is_an_error();
  another_file_stays_out();
  the_examples_link();
  return ct::report("alpaca_references_test");
}
