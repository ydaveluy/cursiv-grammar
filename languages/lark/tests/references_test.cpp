// How names link to rules, terminals, template parameters and the names of
// `%declare` and `%import`, and what the editor makes of those links.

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
#include "cursiv/workspace/WorkspaceManager.hpp"
#include "lark/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<lark::LarkServices, lark::LarkSharedServices> language =
      cursiv::createLspLanguage<lark::LarkServices, lark::LarkSharedServices,
                                lark::install_core_module,
                                lark::install_lsp_module>();
  const lark::LarkServices& services = language.language;
  const lark::LarkSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Declaration or Binding named '" +
         std::string(name) + "'.";
}

void a_name_links_to_its_declaration() {
  const World world;
  for (const auto* const text : {
           "start: ex<|>pr NUM\n<|expr|>: \"e\"\nNUM: /1/\n",
           "start: N<|>UM\n<|NUM|>: /1/\n",
           "%declare <|OPEN|>\nstart: OP<|>EN\n",
           "%import common.<|WORD|>\nstart: WO<|>RD\n",
           "%import common.INT -> <|NUMBER|>\nstart: NUM<|>BER\n",
           "%import common (WS, <|LETTER|>)\nstart: LET<|>TER\n%ignore WS\n",
           "sep{<|item|>, d}: it<|>em (d item)*\nstart: sep{\"a\", \",\"}\n",
           "<|sep|>{i}: i\nstart: s<|>ep{\"a\"}\n",
           "%ignore <|>WS\n<|WS|>: \" \"\n",
           // A rule that `%override` writes may call itself.
           "expr: \"a\"\n%override <|expr|>: ex<|>pr \"b\"\n",
           // `%override` replaces the rule or the imported name.
           "start: ex<|>pr\nexpr: \"a\"\n%override <|expr|>: \"b\"\n",
           "%import .b.N\nstart: <|>N\n%override <|N|>: \"n\"\n",
           "%override <|N|>: \"n\"\n%import .b.N\n%extend N: \"m\"\n"
           "start: <|>N\n",
           "%override i: \"a\"\nt{<|i|>}: <|>i\n",
           // `%extend` adds to a definition and does not replace it.
           "<|e|>: \"a\"\n%extend e: \"b\" <|>e\n",
           "start: ex<|>pr\n%extend expr: \"b\"\n<|expr|>: \"a\"\n",
           "%override <|N|>: \"n\"\n%extend N: <|>N\n",
           // The last `%override` wins.
           "e: \"a\"\n%override e: \"b\"\n%override <|e|>: \"c\"\n"
           "start: <|>e\n",
       })
    ct::expectGoToDefinition(world.services, {.text = text});
  ct::expectFindReferences(
      world.services,
      {.text = "%import common.<|NUMBER|>\nstart: <|NUM<|>BER|>\n"
               "%extend <|NUMBER|>: \"x\"\n%ignore <|NUMBER|>\n",
       .includeDeclaration = true});
}

void a_name_renames_everywhere() {
  const World world;
  ct::expectRename(world.services,
                   {.text = "<|ex<|>pr|>: \"a\" <|expr|>?\n"
                            "%override <|expr|>: <|expr|> \"b\"\n",
                    .newName = "term"});
  ct::expectRename(world.services,
                   {.text = "%import common.INT -> <|N|>\nstart: <|N<|>|>\n",
                    .newName = "M"});
  ct::expectRename(world.services, {.text = "a{<|i|>}: <|i<|>|>\n"
                                            "b{i}: i\n",
                                    .newName = "j"});
  for (const auto* const text :
       {"start: <|e<|>|>\n<|e|>: \"a\"\n%extend <|e|>: \"b\" <|e|>\n",
        "start: <|e|>\n<|e|>: \"a\"\n%extend <|e|>: \"b\" <|e<|>|>\n"})
    ct::expectRename(world.services, {.text = text, .newName = "f"});
  // A template parameter is renamed even when `%import` takes its name.
  ct::expectRename(
      world.services,
      {.text = "%import .b.i\nt{<|i|>}: <|i<|>|>\n", .newName = "j"});
}

void an_imported_name_keeps_its_text() {
  const World world;
  for (const std::string_view text :
       {"%import common.WORD\nstart: WORD\n",
        "%import common.WORD\nstart: WORD\n%override WORD: \"w\"\n"}) {
    const auto document = ct::parseHelper(world.services, std::string(text));
    for (const auto offset : {text.find("WORD"), text.find(": WORD") + 2}) {
      const auto position = document->textDocument().positionAt(
          static_cast<cursiv::TextOffset>(offset), cursiv::kNoCancel);
      CHECK(!world.services.renameProvider->prepareRename(*document, position,
                                                          cursiv::kNoCancel));
      bool refused = false;
      try {
        (void)world.services.renameProvider->rename(*document, position, "TERM",
                                                    cursiv::kNoCancel);
      } catch (const cursiv::RequestError&) {
        refused = true;
      }
      CHECK(refused);
    }
  }
}

void an_unknown_name_is_an_error() {
  const World world;
  const auto result =
      ct::validationHelper(world.services, "start: missing \"a\"\n");
  ct::expectError(result, unresolved("missing"), {.offset = 7, .length = 7});
  CHECK(result.diagnostics.size() == 1);
  CHECK(ct::validationHelper(world.services, "a{x}: x\nstart: x\n")
            .diagnostics.size() == 1);
  CHECK(ct::validationHelper(world.services,
                             "%import python.expr\nstart: python__term\n")
            .diagnostics.empty());
}

// A terminal and `%ignore` take terminals only.
void a_terminal_refuses_rules() {
  const World world;
  const auto result = ct::validationHelper(
      world.services,
      "r: \"a\"\n%declare D\n%import common.w\nA: r w D\n%ignore r\n");
  CHECK(result.diagnostics.size() == 3);
  ct::expectError(result, unresolved("r"));
  ct::expectError(result, unresolved("w"));
  for (const auto* const text :
       {"item: \"a\"\nB: \"b\"\n%declare C\nA: <|>\n",
        "item: \"a\"\nB: \"b\"\n%declare C\n%ignore <|>\n"})
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text = text,
            .assertion = [](const cursiv::lsp::CompletionList& list) {
              CHECK(ct::offers(list, "B"));
              CHECK(ct::offers(list, "C"));
              CHECK(!ct::offers(list, "item"));
            }});
}

void a_file_sees_its_own_names() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.lark", "digit: \"1\"\n"},
               {"file:///two.lark", "start: digit\n"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.lark").document,
                  {.message = unresolved("digit")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "%declare OPEN\nitem: \"a\"\nstart{arg}: <|>\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            for (const auto* const name : {"OPEN", "item", "start", "arg"})
              CHECK(ct::offers(list, name));
            CHECK(!ct::offers(list, "digit"));
          }});
}

void a_missing_name_is_not_offered() {
  const World world;
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "start: <|>item\nitem: \"a\"\n%override :\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "item"));
            CHECK(!ct::offers(list, ""));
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
  a_name_links_to_its_declaration();
  a_name_renames_everywhere();
  an_imported_name_keeps_its_text();
  an_unknown_name_is_an_error();
  a_terminal_refuses_rules();
  a_file_sees_its_own_names();
  a_missing_name_is_not_offered();
  the_examples_link();
  return ct::report("lark_references_test");
}
