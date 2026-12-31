// How calls link to productions and `<NAME>` to token labels, and what the
// editor makes of those links.

#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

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
#include "javacc/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<javacc::JavaccServices, javacc::JavaccSharedServices>
      language = cursiv::createLspLanguage<
          javacc::JavaccServices, javacc::JavaccSharedServices,
          javacc::install_core_module, javacc::install_lsp_module>();
  const javacc::JavaccServices& services = language.language;
  const javacc::JavaccSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unit(std::string_view productions, std::string_view options = "") {
  return std::string(options) + "PARSER_BEGIN(P) class P {} PARSER_END(P)\n" +
         std::string(productions);
}

std::string unresolved(std::string_view type, std::string_view name) {
  return "Could not resolve reference to " + std::string(type) + " named '" +
         std::string(name) + "'.";
}

void a_name_links_to_its_declaration() {
  const World world;
  for (const auto* const text : {
           // A call, before and after the production.
           "void a() : {} { b<|>bb() }\nvoid <|bbb|>() : {} { \"b\" }\n",
           "JAVACODE void <|skip|>() {}\nvoid a() : {} { sk<|>ip() }\n",
           // A token of a TOKEN list, of an expansion and of another regex.
           "TOKEN : { <<|ID|>: [\"a\"-\"z\"]> }\nvoid a() : {} { <I<|>D> }\n",
           "void a() : {} { <<|NUM|>: \"1\"> <N<|>UM> }\n",
           "TOKEN : { <N: (<D<|>IGIT>)+> | <#<|DIGIT|>: [\"0\"-\"9\"]> }\n"
           "void a() : {} { <N> }\n",
           // A token definition may use what an expansion may not.
           "SKIP : { <<|C|>: \"c\"> }\nTOKEN : { <TWO: <<|>C> \"x\"> }\n",
           "TOKEN : { <#<|D|>: \"d\"> }\nvoid a() : {} { <TWO: <<|>D> \"x\"> "
           "}\n",
       })
    ct::expectGoToDefinition(world.services, {.text = unit(text)});
  ct::expectFindReferences(
      world.services, {.text = unit("TOKEN : { <<|ID|>: \"i\"> }\n"
                                    "void a() : {} { <<|I<|>D|>> <<|ID|>> }\n"),
                       .includeDeclaration = true});
}

// A production and a token may share a name.
void a_rename_changes_its_own_kind() {
  const World world;
  ct::expectRename(world.services,
                   {.text = unit("TOKEN : { <Id: \"i\"> }\n"
                                 "void <|I<|>d|>() : {} { <Id> <|Id|>() }\n"),
                    .newName = "Name"});
  ct::expectRename(world.services,
                   {.text = unit("TOKEN : { <<|Id|>: \"i\"> }\n"
                                 "void Id() : {} { <<|I<|>d|>> Id() }\n"),
                    .newName = "NAME"});
}

void an_unknown_name_is_an_error() {
  const World world;
  const auto result = ct::validationHelper(
      world.services, unit("void a() : {} { missing() <NONE> }\n"));
  CHECK(result.diagnostics.size() == 2);
  ct::expectError(result, unresolved("NonTerminal", "missing"));
  ct::expectError(result, unresolved("ComplexRegex", "NONE"));

  const auto listed =
      ct::validationHelper(world.services, unit("TOKEN : { <NONE> }\n"));
  ct::expectWarning(listed, unresolved("ComplexRegex", "NONE"));

  // An expansion takes neither a private token nor a skipped one.
  const auto refused = ct::validationHelper(
      world.services, unit("TOKEN : { <#D: \"d\"> }\nSKIP : { <W: \" \"> }\n"
                           "void a() : {} { <D> <W> }\n"));
  CHECK(refused.diagnostics.size() == 2);
  ct::expectError(refused, unresolved("ComplexRegex", "D"));
  ct::expectError(refused, unresolved("ComplexRegex", "W"));

  // The user's token manager defines the tokens, not the productions.
  const auto own = ct::validationHelper(
      world.services, unit("TOKEN : { <A: (<NONE>)+> }\n"
                           "void a() : {} { missing() <NONE> }\n",
                           "options { user_token_manager = true; }\n"));
  CHECK(own.diagnostics.size() == 1);
  ct::expectError(own, unresolved("NonTerminal", "missing"));
}

void a_file_sees_its_own_names() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.jj", unit("void other() : {} { \"o\" }\n")},
               {"file:///two.jj", unit("void a() : {} { other() }\n")}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.jj").document,
                  {.message = unresolved("NonTerminal", "other")});
  const auto offers = [&world](std::string text,
                               std::vector<std::string> names) {
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text = std::move(text),
            .assertion = [names](const cursiv::lsp::CompletionList& list) {
              for (const auto& name : names) CHECK(ct::offers(list, name));
              CHECK(!ct::offers(list, "other"));
            }});
  };
  offers(unit("TOKEN : { <ID: \"i\"> }\nvoid a() : {} { <<|>> }\n"), {"ID"});
  offers(unit("void b() : {} { \"b\" }\nvoid a() : {} { b<|> }\n"), {"b"});
  // A call may be completed right after a token.
  offers(unit("TOKEN : { <ID: \"i\"> }\nvoid bb() : {} { \"b\" }\n"
              "void a() : {} { <ID> b<|> }\n"),
         {"bb"});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = unit("TOKEN : { <N: \"1\"> | <#D: \"d\"> }\n"
                       "MORE : { <M: \"m\"> }\nvoid a() : {} { <<|>> }\n"),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "N"));
            CHECK(!ct::offers(list, "D"));
            CHECK(!ct::offers(list, "M"));
          }});
}

// CalcInput.jj leaves its tokens to a token manager of its own.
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
  a_name_links_to_its_declaration();
  a_rename_changes_its_own_kind();
  an_unknown_name_is_an_error();
  a_file_sees_its_own_names();
  the_examples_link();
  return ct::report("javacc_references_test");
}
