// How `$macro`s link to the definition above them and `<table>`s to their
// declaration.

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
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/WorkspaceManager.hpp"
#include "pf/LspModule.hpp"
#include "pf/ast.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<pf::PfServices, pf::PfSharedServices> language =
      cursiv::createLspLanguage<pf::PfServices, pf::PfSharedServices,
                                pf::install_core_module,
                                pf::install_lsp_module>();
  const pf::PfServices& services = language.language;
  const pf::PfSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Var named '" + std::string(name) +
         "'.";
}

void each_kind_of_use_links() {
  const World world;
  for (const auto* const text : {
           "<|ext|> = \"em0\"\npass on <|>$ext from any to any\n",
           "<|a|> = \"10.0.0.1\"\npass from <|>$a to any\n",
           "<|a|> = \"em0\"\npass from (<|>$a) to any\n",
           "<|a|> = \"10.0.0.1\"\npass from any to any rdr-to <|>$a\n",
           "<|a|> = \"em0\"\npass from any to any route-to (em0 <|>$a)\n",
           "<|p|> = \"{ 80 }\"\npass from any to any port <|>$p\n",
           // The last definition above the use.
           "p = \"1\"\n<|p|> = \"2\"\npass from any to any port <|>$p\n"
           "p = \"3\"\n",
           "table <<|t|>> persist\nblock from <<|>t> to any\n",
           // A table may be declared below.
           "block from <<|>t> to any\ntable <<|t|>> persist\n",
           "table <<|t|>> persist\n"
           "pass from any to any keep state (overload <<|>t>)\n",
       })
    ct::expectGoToDefinition(world.services, {.text = text});
  // pf expands a macro wherever it stands.
  for (const auto* const line : {
           "table <t> { 10.0.0.1, ! <|>$a/8 }",
           "pass proto icmp all icmp-type <|>$a",
           "pass proto icmp all icmp-type { echoreq code <|>$a }",
           "pass proto <|>$a all",
           "pass proto { tcp, <|>$a } all",
           "pass from any to any rdr-to em0 port <|>$a",
           "pass from any to any rdr-to em0 port 1:<|>$a",
           "queue q on <|>$a bandwidth 1M",
           "pass from any to any route-to (<|>$a 10.0.0.1)",
           "set loginterface <|>$a",
           "pass received-on <|>$a all",
           "pass log (to <|>$a) all",
           "pass from any os <|>$a to any",
           "pass from any os { \"Linux\", <|>$a } to any",
           "pass all tag <|>$a",
           "pass all ! tagged <|>$a",
           "pass all set queue <|>$a",
           "pass all set queue (q, <|>$a)",
           "block return-icmp(<|>$a) all",
           "block return-icmp(1, <|>$a) all",
           "block return-icmp6(<|>$a) all",
       })
    ct::expectGoToDefinition(
        world.services, {.text = "<|a|> = \"x\"\n" + std::string(line) + "\n"});
}

void references_and_rename() {
  const World world;
  ct::expectFindReferences(
      world.services, {.text = "table <<|<|>t|>> persist\nblock from <<|t|>>\n",
                       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "table <<|<|>t|>> persist\nblock from <<|t|>>\n",
                    .newName = "bad"});

  // Each anchor may declare the table.
  ct::expectRename(world.services,
                   {.text = "anchor \"a\" {\n table <<|t|>> persist\n"
                            " block from <<|t|>>\n}\n"
                            "anchor \"b\" {\n table <<|t|>> persist\n"
                            " block from <<|<|>t|>>\n}\n",
                    .newName = "bad"});

  // `$x` as the name of an anchor is not linked and is renamed all the same.
  const auto document = ct::parseHelper(
      world.services, "x = \"1\"\nx = \"2\"\npass on $x all\nanchor $x\n");
  const auto edit = world.services.renameProvider->rename(
      *document, document->textDocument().positionAt(25), "$y",
      cursiv::kNoCancel);
  REQUIRE(edit && edit->changes);
  std::string texts;
  for (const auto& change : edit->changes->at(document->uri))
    texts += change.newText + " ";
  CHECK(edit->changes->at(document->uri).size() == 4);
  CHECK(texts.find("$y $y") != std::string::npos);
}

void an_unknown_macro_is_an_error() {
  const World world;
  for (const auto* const text : {
           "pass on $no\n",
           "pass on $no\nno_2 = \"em0\"\n",
           "table <t> { $no }\n",
           "pass proto $no all\n",
           "pass proto icmp all icmp-type $no\n",
           "pass from any to any rdr-to em0 port $no\n",
       }) {
    const auto result = ct::validationHelper(world.services, text);
    ct::expectError(result, unresolved("$no"));
    CHECK(result.diagnostics.size() == 1);
  }
  for (const auto* const text : {
           "block from <no> to any\n",
           "include \"macros.conf\"\npass on $no\n",
           "pass on $a.b\n",
       })
    CHECK(ct::validationHelper(world.services, text).diagnostics.empty());
}

void completion_offers_the_names_in_scope() {
  const World world;
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "a = \"em0\"\ntable <t> persist\npass on <|>$a\n"
                  "b = \"em1\"\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "$a"));
            CHECK(!ct::offers(list, "$b"));
            CHECK(!ct::offers(list, "t"));
          }});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "a = \"em0\"\ntable <t> persist\nblock from <<|>\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "t"));
            CHECK(!ct::offers(list, "$a"));
          }});
}

void completion_offers_macros_in_every_place() {
  const World world;
  for (const auto* const line : {"table <t> { <|>$a }", "pass proto <|>$a all",
                                 "pass proto icmp all icmp-type <|>$a",
                                 "pass from any to any rdr-to em0 port <|>$a"})
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text = "a = \"x\"\n" + std::string(line) + "\n",
            .assertion = [](const cursiv::lsp::CompletionList& list) {
              CHECK(ct::offers(list, "$a"));
            }});
}

void a_file_ignores_the_names_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///one.pf", "a = \"em0\"\n"}, {"file:///two.pf", "pass on $a\n"}},
      cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.pf").document,
                  {.message = unresolved("$a")});
}

// An include is textual: the files on both sides share their macros.
void an_included_file_may_use_any_macro() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///main.pf", "a = \"em0\"\ninclude \"/etc/rules.pf\"\n"},
               {"file:///rules.pf", "pass on $a\n"},
               {"file:///other.pf", "pass on $a\n"}},
              cursiv::kNoCancel, {.validation = true});
  CHECK(files.at("file:///rules.pf").document->diagnostics.empty());
  ct::expectIssue(*files.at("file:///other.pf").document,
                  {.message = unresolved("$a")});
}

// example7.pf is one line of a manual: its macro is set elsewhere.
void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    CHECK(result.diagnostics.empty() ==
          (entry.path().filename() != "example7.pf"));
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  each_kind_of_use_links();
  references_and_rename();
  an_unknown_macro_is_an_error();
  completion_offers_the_names_in_scope();
  completion_offers_macros_in_every_place();
  a_file_ignores_the_names_of_other_files();
  an_included_file_may_use_any_macro();
  the_examples_link();
  return ct::report("pf_references_test");
}
