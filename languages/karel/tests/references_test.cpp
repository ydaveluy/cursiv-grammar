// How instruction calls link, and what the editor makes of those links.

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
#include "karel/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<karel::KarelServices, karel::KarelSharedServices>
      language = cursiv::createLspLanguage<
          karel::KarelServices, karel::KarelSharedServices,
          karel::install_core_module, karel::install_lsp_module>();
  const karel::KarelServices& services = language.language;
  const karel::KarelSharedServices& shared = *language.shared;
};

std::string program(std::string_view definitions, std::string_view body) {
  return "BEGINNING-OF-PROGRAM " + std::string(definitions) +
         " BEGINNING-OF-EXECUTION " + std::string(body) +
         " END-OF-EXECUTION END-OF-PROGRAM";
}

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Definition named '" +
         std::string(name) + "'.";
}

void a_call_links_to_its_definition() {
  const World world;
  // A definition may call a later one, and itself.
  ct::expectGoToDefinition(
      world.services,
      {.text = program("DEFINE a AS b<|> DEFINE <|b|> AS MOVE", "a")});
  ct::expectFindReferences(
      world.services,
      {.text = program("DEFINE <|<|>spin|> AS TURNLEFT "
                       "DEFINE two AS BEGIN <|spin|> <|spin|> END",
                       "<|spin|>"),
       .includeDeclaration = true});
  ct::expectRename(
      world.services,
      {.text = program("DEFINE <|spin|> AS TURNLEFT", "<|<|>spin|> two"),
       .newName = "twist"});
}

void an_unknown_instruction_is_an_error() {
  const World world;
  const auto result = ct::validationHelper(world.services, program("", "jump"));
  ct::expectError(result, unresolved("jump"));
  CHECK(result.diagnostics.size() == 1);
}

void built_in_instructions_are_known_in_any_case() {
  const World world;
  CHECK(ct::validationHelper(
            world.services,
            program("", "move turnleft PickBeeper putbeeper TurnOff"))
            .diagnostics.empty());
  // A definition of the same name wins.
  ct::expectGoToDefinition(
      world.services,
      {.text = program("DEFINE <|turnleft|> AS MOVE", "<|>turnleft")});
}

void completion_offers_the_definitions_of_the_file() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///other.karel", program("DEFINE elsewhere AS MOVE", "")}},
      cursiv::kNoCancel, {.validation = true});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = program("DEFINE spin AS TURNLEFT", "<|>"),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "spin"));
            CHECK(!ct::offers(list, "elsewhere"));
          }});
  files.parse({{"file:///two.karel", program("", "elsewhere")}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.karel").document,
                  {.message = unresolved("elsewhere")});
}

void the_examples_link() {
  const World world;
  for (const auto* const path :
       {CURSIV_EXAMPLE1, CURSIV_EXAMPLE_DIR "/harvester.karel", CURSIV_PATROL})
    CHECK(ct::validationHelper(world.services, ct::readFile(path))
              .diagnostics.empty());
}

}  // namespace

int main() {
  ct::countExpectations();
  a_call_links_to_its_definition();
  an_unknown_instruction_is_an_error();
  built_in_instructions_are_known_in_any_case();
  completion_offers_the_definitions_of_the_file();
  the_examples_link();
  return ct::report("karel_references_test");
}
