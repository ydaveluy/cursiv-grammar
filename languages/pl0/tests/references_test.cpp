// How names link, and what the editor makes of those links.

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
#include "pl0/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<pl0::Pl0Services, pl0::Pl0SharedServices> language =
      cursiv::createLspLanguage<pl0::Pl0Services, pl0::Pl0SharedServices,
                                pl0::install_core_module,
                                pl0::install_lsp_module>();
  const pl0::Pl0Services& services = language.language;
  const pl0::Pl0SharedServices& shared = *language.shared;
};

void a_name_links_to_its_declaration() {
  const World world;
  // A constant, a variable, a procedure, and names in any letter case.
  for (const auto* const text :
       {"CONST <|n|> = 1; VAR x; x := <|>n.", "VAR <|x|>; ! <|>X.",
        "VAR <|x|>; BEGIN ?x; <|>x := 1 END.", "VAR <|x|>; WRITE <|>x.",
        "PROCEDURE <|p|>; ; CALL <|>p.", "PROCEDURE <|p|>; CALL <|>P; ."})
    ct::expectGoToDefinition(world.services, {.text = text});
  // The innermost declaration of the kind wins.
  ct::expectGoToDefinition(
      world.services,
      {.text = "VAR x; PROCEDURE p; VAR <|x|>; x := <|>x; CALL p."});
  ct::expectGoToDefinition(
      world.services, {.text = "VAR <|x|>; PROCEDURE p; VAR x; ; x := <|>x."});
  // A procedure declared below does not hide an outer one.
  ct::expectGoToDefinition(world.services,
                           {.text = "PROCEDURE <|q|>; ; PROCEDURE p; "
                                    "PROCEDURE a; CALL <|>q; PROCEDURE q; ; "
                                    "CALL q; CALL p."});
}

void uses_are_found_and_renamed() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = "VAR <|<|>x|>; BEGIN <|x|> := <|X|> + 1; ?<|x|> END.",
       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "VAR <|x|>; BEGIN <|<|>x|> := 1; WRITE <|X|> END.",
                    .newName = "total"});
}

void a_wrong_name_is_an_error() {
  const World world;
  struct Case {
    std::string_view text;
    std::string_view message;
  };
  for (const auto& [text, message] :
       {Case{"VAR a; a := b.",
             "Could not resolve reference to ConstDecl or VarDecl named "
             "'b'."},
        Case{"CONST c = 1; c := 2.",
             "Could not resolve reference to VarDecl named 'c'."},
        Case{"VAR v; CALL v.",
             "Could not resolve reference to Procedure named 'v'."},
        Case{"PROCEDURE a; CALL b; PROCEDURE b; ; .",
             "Could not resolve reference to Procedure named 'b'."},
        Case{"PROCEDURE p; VAR v; ; ! v.",
             "Could not resolve reference to ConstDecl or VarDecl named "
             "'v'."}}) {
    const auto result = ct::validationHelper(world.services, std::string(text));
    ct::expectError(result, std::string(message));
    CHECK(result.diagnostics.size() == 1);
  }
}

void completion_offers_the_names_of_the_kind() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///other.pl0", "VAR elsewhere; ."}}, cursiv::kNoCancel);
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "CONST c = 1; VAR v; PROCEDURE p; ; v := <|>.",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "c"));
            CHECK(ct::offers(list, "v"));
            CHECK(!ct::offers(list, "p"));
            CHECK(!ct::offers(list, "elsewhere"));
          }});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "VAR v; PROCEDURE p; ; CALL <|>.",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "p"));
            CHECK(!ct::offers(list, "v"));
          }});
}

void completion_stops_at_the_caret() {
  const World world;
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "PROCEDURE a; CALL <|>; PROCEDURE b; ; .",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "a"));
            CHECK(!ct::offers(list, "b"));
          }});
}

void a_file_ignores_the_names_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.pl0", "VAR x; ."}, {"file:///two.pl0", "! x."}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(
      *files.at("file:///two.pl0").document,
      {.message =
           "Could not resolve reference to ConstDecl or VarDecl named 'x'."});
}

void the_examples_link() {
  const World world;
  for (const auto* const path : {CURSIV_EXAMPLE_DIR "/example/example1.pl0",
                                 CURSIV_EXAMPLE_DIR "/example/example2.pl0",
                                 CURSIV_EXAMPLE_DIR "/example/example3.pl0",
                                 CURSIV_EXAMPLE_DIR "/example/numbers.pl0",
                                 CURSIV_TEST_DIR "/constructs.pl0"})
    CHECK(ct::validationHelper(world.services, ct::readFile(path))
              .diagnostics.empty());
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_its_declaration();
  uses_are_found_and_renamed();
  a_wrong_name_is_an_error();
  completion_offers_the_names_of_the_kind();
  completion_stops_at_the_caret();
  a_file_ignores_the_names_of_other_files();
  the_examples_link();
  return ct::report("pl0_references_test");
}
