// How line numbers link, and what the editor makes of those links.

#include <filesystem>
#include <string>
#include <string_view>

#include "basic/LspModule.hpp"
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
  cursiv::CoreLanguage<basic::BasicServices, basic::BasicSharedServices>
      language = cursiv::createLspLanguage<
          basic::BasicServices, basic::BasicSharedServices,
          basic::install_core_module, basic::install_lsp_module>();
  const basic::BasicServices& services = language.language;
  const basic::BasicSharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view number) {
  return "Could not resolve reference to Line named '" + std::string(number) +
         "'.";
}

void a_jump_links_to_its_line() {
  const World world;
  for (const auto* const jump :
       {"GOTO <|>200", "GOSUB <|>200", "GOSUB <|>200: END",
        "FOR I=1 TO 2 GOSUB <|>200 NEXT I", "IF A THEN <|>200",
        "IF A THEN GOTO <|>200", "ON A GOTO 10, <|>200",
        "ON A GOSUB <|>200, 10", "ONERR GOTO <|>200", "GOTO <|>0200"})
    ct::expectGoToDefinition(
        world.services,
        {.text = std::string("10 ") + jump + "\n<|200|> RETURN\n"});
}

void uses_are_found_and_renamed() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = "10 GOTO <|100|>\n20 GOSUB <|100|>\n<|<|>100|> RETURN\n",
       .includeDeclaration = true});
  ct::expectRename(world.services, {.text = "10 GOTO <|<|>100|>\n<|100|> END\n",
                                    .newName = "500"});
  // Every line of one number is renamed with it.
  ct::expectRename(world.services,
                   {.text = "10 GOTO <|<|>100|>\n<|100|> END\n<|100|> END\n",
                    .newName = "500"});
}

void renaming_a_variable_leaves_the_other_names() {
  const World world;
  ct::expectRename(world.services,
                   {.text = "10 <|<|>A|> = 1 : A$ = \"X\"\n", .newName = "B"});
}

void a_missing_line_is_reported() {
  const World world;
  for (const auto* const jump : {"GOTO 80", "GOSUB 80", "IF A THEN GOTO 80"}) {
    const auto result =
        ct::validationHelper(world.services, std::string("10 ") + jump + "\n");
    ct::expectError(result, unresolved("80"));
    CHECK(result.diagnostics.size() == 1);
  }
  for (const auto* const jump :
       {"IF A THEN 80", "ON A GOTO 80", "ON A GOSUB 80", "ONERR GOTO 80"}) {
    const auto result =
        ct::validationHelper(world.services, std::string("10 ") + jump + "\n");
    ct::expectWarning(result, unresolved("80"));
    CHECK(result.diagnostics.size() == 1);
  }
  // A computed jump names no line, and an included file may hold any line.
  CHECK(ct::validationHelper(world.services, "10 GOSUB 80 + 1\n")
            .diagnostics.empty());
  CHECK(
      ct::validationHelper(world.services, "10 INCLUDE \"a.bas\"\n20 GOTO 80\n")
          .diagnostics.empty());
}

void a_program_ignores_the_lines_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///one.bas", "100 END\n"}, {"file:///two.bas", "10 GOTO 100\n"}},
      cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.bas").document,
                  {.message = unresolved("100")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "200 END\n10 GOTO <|>",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "200"));
            CHECK(!ct::offers(list, "100"));
          }});
}

// maintest.bas jumps to a line 80 that it does not have.
void the_examples_link() {
  const World world;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR "/example")) {
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    if (entry.path().filename() == "maintest.bas") {
      CHECK(result.diagnostics.size() == 1);
      ct::expectError(result, unresolved("80"));
    } else {
      CHECK(result.diagnostics.empty());
    }
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_jump_links_to_its_line();
  uses_are_found_and_renamed();
  renaming_a_variable_leaves_the_other_names();
  a_missing_line_is_reported();
  a_program_ignores_the_lines_of_other_files();
  the_examples_link();
  return ct::report("basic_references_test");
}
