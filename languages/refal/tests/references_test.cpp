// How called names link to the functions, the `$EXTERN` names and the built-in
// functions, and what the editor makes of those links.

#include <filesystem>
#include <string>
#include <string_view>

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
#include "cursiv/rpc/RequestError.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "cursiv/workspace/WorkspaceManager.hpp"
#include "refal/LspModule.hpp"
#include "refal/ast.hpp"
#include "refal/workspace/RefalWorkspaceManager.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<refal::RefalServices, refal::RefalSharedServices>
      language = cursiv::createLspLanguage<
          refal::RefalServices, refal::RefalSharedServices,
          refal::install_core_module, refal::install_lsp_module>();
  const refal::RefalServices& services = language.language;
  const refal::RefalSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to FunctionDef or ExternalName named '" +
         std::string(name) + "'.";
}

void a_call_links_to_its_declaration() {
  const World world;
  for (const auto* const text : {
           "Go { = <P<|>al 1>; }\n<|Pal|> { e.1 = e.1; }\n",
           "$EXTERN <|Symb|>, Numb;\nGo { = <Sy<|>mb 1>; }\n",
           "<|\"Pal\"|> { = ; }\nGo { = <P<|>al>; }\n",
       })
    ct::expectGoToDefinition(world.services, {.text = text});
  ct::expectFindReferences(
      world.services,
      {.text = "<|Pal|> { e.1 = <<|P<|>al|> e.1> (Pal <Mu Pal>); }\n",
       .includeDeclaration = true});
  ct::expectRename(world.services, {.text = "Go { = <<|P<|>al|> <<|Pal|>>>; }\n"
                                            "<|Pal|> { = Pal; }\n",
                                    .newName = "Check"});
}

void an_unknown_function_is_an_error() {
  const World world;
  const auto result =
      ct::validationHelper(world.services, "Go { = <Missing s.1>; }");
  ct::expectError(result, unresolved("Missing"), {.offset = 8, .length = 7});
  CHECK(result.diagnostics.size() == 1);
  CHECK(ct::validationHelper(world.services,
                             "Go { = <Prout <+ 1 2> <Ev-met> <Add 1 2>>; }")
            .diagnostics.empty());
}

// The case of a name and `-` against `_` tell two functions apart.
void names_are_matched_as_written() {
  const World world;
  ct::expectRename(
      world.services,
      {.text = "<|Len<|>W|> { e.1 = <Lenw e.1>; }\n", .newName = "Length"});
  const auto result =
      ct::validationHelper(world.services, "A-b { = <prout <A_b>>; }");
  ct::expectError(result, unresolved("prout"));
  ct::expectError(result, unresolved("A_b"));
}

void an_external_name_keeps_its_text() {
  const World world;
  const auto document =
      ct::parseHelper(world.services, "$EXTERN Prout;\nGo { = <Prout>; }");
  for (const auto character : {9U, 24U}) {
    const auto position =
        document->textDocument().positionAt(character, cursiv::kNoCancel);
    CHECK(!world.services.renameProvider->prepareRename(*document, position,
                                                        cursiv::kNoCancel));
    bool refused = false;
    try {
      (void)world.services.renameProvider->rename(*document, position, "Out",
                                                  cursiv::kNoCancel);
    } catch (const cursiv::RequestError&) {
      refused = true;
    }
    CHECK(refused);
  }
}

void the_built_in_functions_are_known() {
  const World world;
  const auto library = world.shared.documents->getDocument(refal::kLibraryUri);
  REQUIRE(library);
  CHECK(library->diagnostics.empty());
  // The library is read-only.
  const auto use = ct::parseHelper(world.services, "Go { = <Add 1 2>; }");
  CHECK(!world.services.renameProvider->prepareRename(
      *use, use->textDocument().positionAt(9, cursiv::kNoCancel),
      cursiv::kNoCancel));
  // A file's own function hides the built-in one.
  ct::expectGoToDefinition(
      world.services, {.text = "<|Prout|> { = ; }\nGo { = <Pro<|>ut>; }\n"});

  const auto document = ct::parseHelper(world.services, "Go { = <Prout 1>; }");
  const auto* const program =
      document->parseResult.valueAs<refal::ast::Program>();
  REQUIRE(program && program->items.size() == 1);
  const auto* const go =
      cursiv::ast_cast<refal::ast::FunctionDef>(program->items[0]);
  REQUIRE(go);
  const auto* const call =
      cursiv::ast_cast<refal::ast::Call>(go->sentences[0]->result[0]);
  REQUIRE(call);
  const auto* const name =
      cursiv::ast_cast<refal::ast::CalledName>(call->body[0]);
  REQUIRE(name);
  const auto* const target = name->function.get<refal::ast::ExternalName>();
  REQUIRE(target);
  CHECK(target->getDocument()->uri == refal::kLibraryUri);
}

void a_file_sees_its_own_functions() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.ref", "$ENTRY Other { = ; }"},
               {"file:///two.ref", "Go { = <Other>; }"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.ref").document,
                  {.message = unresolved("Other")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "$EXTERN Symb;\nPal { = ; }\nGo { = <<|>>; }\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            for (const auto* const name : {"Symb", "Pal", "Go", "Prout"})
              CHECK(ct::offers(list, name));
            CHECK(!ct::offers(list, "Other"));
          }});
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
  a_call_links_to_its_declaration();
  an_unknown_function_is_an_error();
  names_are_matched_as_written();
  an_external_name_keeps_its_text();
  the_built_in_functions_are_known();
  a_file_sees_its_own_functions();
  the_examples_link();
  return ct::report("refal_references_test");
}
