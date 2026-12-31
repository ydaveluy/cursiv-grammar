// How GOTO and GOSUB link to labels, and what the editor makes of those links.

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
#include "robotwars/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<robotwars::RobotwarsServices,
                       robotwars::RobotwarsSharedServices>
      language = cursiv::createLspLanguage<
          robotwars::RobotwarsServices, robotwars::RobotwarsSharedServices,
          robotwars::install_core_module, robotwars::install_lsp_module>();
  const robotwars::RobotwarsServices& services = language.language;
  const robotwars::RobotwarsSharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Label named '" + std::string(name) +
         "'.";
}

void names_link() {
  const World world;
  ct::expectGoToDefinition(world.services,
                           {.text = "<|SCAN|>\n GOTO <|>SCAN\n"});
  ct::expectGoToDefinition(
      world.services, {.text = "MAIN\n GOSUB <|>FIRE\n<|FIRE|>\n ENDSUB\n"});
  ct::expectFindReferences(
      world.services,
      {.text = "<|<|>SCAN|>\n GOTO <|SCAN|>\n IF AIM > 0 GOSUB <|SCAN|>\n",
       .includeDeclaration = true});
  ct::expectRename(world.services, {.text = "<|SCAN|>\n GOTO <|<|>SCAN|>\n",
                                    .newName = "LOOK"});
}

void an_unknown_name_is_an_error() {
  const World world;
  struct Case {
    std::string text, name;
  };
  const Case cases[] = {
      {"MAIN\n GOSUB FIRE\n", "FIRE"},
      {"MAIN\n GOTO SCAN\n", "SCAN"},
  };
  for (const Case& c : cases) {
    const auto result = ct::validationHelper(world.services, c.text);
    ct::expectError(result, unresolved(c.name));
    CHECK(result.diagnostics.size() == 1);
  }
}

void another_file_stays_out() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.robotwars", "FIRE\n ENDSUB\n"}}, cursiv::kNoCancel,
              {.validation = true});
  files.parse({{"file:///two.robotwars", "MAIN\n GOSUB FIRE\n"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.robotwars").document,
                  {.message = unresolved("FIRE")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "MAIN\n GOTO <|>\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "MAIN"));
            CHECK(!ct::offers(list, "FIRE"));
          }});
}

void the_examples_link() {
  const World world;
  for (const char* const name :
       {"/bottom.robotwars", "/bottomkiller.robotwars", "/dragon.robotwars",
        "/george.robotwars", "/hunter.robotwars", "/mover.robotwars",
        "/random.robotwars", "/scanner.robotwars", "/target.robotwars",
        "/test.robotwars"})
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
  return ct::report("robotwars_references_test");
}
