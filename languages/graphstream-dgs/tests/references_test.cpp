// How node and edge names link, and what the editor makes of those links.

#include <filesystem>
#include <string>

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
#include "graphstreamdgs/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<graphstreamdgs::GraphstreamDgsServices,
                       graphstreamdgs::GraphstreamDgsSharedServices>
      language = cursiv::createLspLanguage<
          graphstreamdgs::GraphstreamDgsServices,
          graphstreamdgs::GraphstreamDgsSharedServices,
          graphstreamdgs::install_core_module,
          graphstreamdgs::install_lsp_module>();
  const graphstreamdgs::GraphstreamDgsServices& services = language.language;
  const graphstreamdgs::GraphstreamDgsSharedServices& shared = *language.shared;
};

std::string unknown(std::string_view type, std::string_view name) {
  return "Could not resolve reference to " + std::string(type) + " named '" +
         std::string(name) + "'.";
}

std::string dgs(std::string_view events) {
  return "DGS004\nh 0 0\n" + std::string(events);
}

void a_name_links_to_the_last_one_added() {
  const World world;
  for (const auto* const use :
       {"cn <|>A", "dn <|>A", "ae E <|>A B", "ae E B > <|>A", "cn \"<|>A\""})
    ct::expectGoToDefinition(
        world.services,
        {.text = dgs(std::string("an <|A|>\nan B\n") + use + "\n")});
  for (const auto* const use : {"ce <|>E", "de <|>E"})
    ct::expectGoToDefinition(
        world.services,
        {.text = dgs(std::string("an A\nae <|E|> A A\n") + use + "\n")});
  ct::expectGoToDefinition(world.services,
                           {.text = dgs("an A\ndn A\nan <|A|>\ncn <|>A\n")});
  // An edge of the same name does not hide the node.
  ct::expectGoToDefinition(world.services,
                           {.text = dgs("an <|A|>\nae A A A\ncn <|>A\n")});
}

void uses_are_found_and_renamed() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = dgs("an <|<|>A|>\nae A <|A|> <|A|>\nde A\ndn <|A|>\n"),
       .includeDeclaration = true});
  ct::expectRename(
      world.services,
      {.text = dgs("an <|<|>A|>\nan B\nae A <|A|> B\n"), .newName = "C"});
  // Only the uses that follow one `an` go with it.
  ct::expectRename(
      world.services,
      {.text = dgs("an A\ndn A\nan <|A|>\ncn <|<|>A|>\n"), .newName = "C"});
  // An edge is not renamed with a node of the same name.
  ct::expectRename(
      world.services,
      {.text = dgs("an A\nae <|<|>A|> A A\nce <|A|>\n"), .newName = "C"});
}

void a_missing_name_is_reported() {
  const World world;
  struct Case {
    std::string_view event;
    std::string_view type;
  };
  for (const Case c : {Case{"ae E A Z", "AddNode"},
                       {"ae E Z A", "AddNode"},
                       {"dn Z", "AddNode"},
                       {"de Z", "AddEdge"},
                       {"dn B\nan B", "AddNode"}}) {
    const auto result = ct::validationHelper(
        world.services, dgs("an A\n" + std::string(c.event) + "\n"));
    ct::expectError(result,
                    unknown(c.type, c.event.starts_with("dn B") ? "B" : "Z"));
    CHECK(result.diagnostics.size() == 1);
  }
  CHECK(ct::validationHelper(world.services, dgs("cn Z a:1\nce Z a:1\n"))
            .diagnostics.empty());
}

void a_removed_name_is_gone() {
  const World world;
  struct Case {
    std::string_view events;
    std::string_view type;
  };
  for (const Case c : {Case{"ae E A B\nde E\nde E", "AddEdge"},
                       {"dn A\ndn A", "AddNode"},
                       {"dn A\nae F A B", "AddNode"},
                       {"cl\nan B\nae G A B", "AddNode"},
                       {"ae E A B\ncl\nde E", "AddEdge"}}) {
    const auto result = ct::validationHelper(
        world.services, dgs("an A\nan B\n" + std::string(c.events) + "\n"));
    ct::expectError(result, unknown(c.type, c.type == "AddNode" ? "A" : "E"));
    CHECK(result.diagnostics.size() == 1);
  }
  // A name added again is there again, and an edge is not a node.
  CHECK(ct::validationHelper(
            world.services,
            dgs("an A\ncl\nan A\nae A A A\nde A\ndn A\nan A\ncn A\n"))
            .diagnostics.empty());
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = dgs("an A\nan B\ncl\nan C\nan D\ndn D\nae E C <|>"),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "C"));
            CHECK(list.items.size() == 1);
          }});
}

void a_file_ignores_the_names_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.dgs", dgs("an Z\n")},
               {"file:///two.dgs", dgs("an A\nan B\ndn Z\n")}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.dgs").document,
                  {.message = unknown("AddNode", "Z")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = dgs("an A\nae E A A\nae F A <|>A\nan B\n"),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "A"));
            CHECK(!ct::offers(list, "E"));
            CHECK(!ct::offers(list, "B"));
          }});
}

void completion_keeps_the_quotes_of_a_name() {
  const World world;
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = dgs("an \"a b\"\nan C\ncn <|>"),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "\"a b\""));
            CHECK(ct::offers(list, "C"));
            CHECK(list.items.size() == 2);
          }});
  // Inside quotes the whole quoted name is replaced, and only once.
  struct Case {
    std::string_view use;
    std::string_view name;
    std::uint32_t end;
  };
  for (const Case c : {Case{"cn '<|>'", "'c d'", 5},
                       {"cn \"a<|>", "\"a b\"", 5},
                       {"cn \"a b<|>\"", "\"a b\"", 8}}) {
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text = dgs("an \"a b\"\nan 'c d'\nan C\n" + std::string(c.use)),
            .assertion = [&](const cursiv::lsp::CompletionList& list) {
              REQUIRE(list.items.size() == 1);
              const auto& edit =
                  std::get<cursiv::TextEdit>(list.items[0].textEdit.value());
              CHECK(edit.newText == c.name);
              CHECK(edit.range.start.character == 3);
              CHECK(edit.range.end.character == c.end);
            }});
  }
}

// bad1.dgs and bad2.dgs are not DGS files.
void the_examples_link() {
  const World world;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR "/example")) {
    if (entry.path().filename().string().starts_with("bad")) continue;
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    CHECK(result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_the_last_one_added();
  uses_are_found_and_renamed();
  a_missing_name_is_reported();
  a_removed_name_is_gone();
  a_file_ignores_the_names_of_other_files();
  completion_keeps_the_quotes_of_a_name();
  the_examples_link();
  return ct::report("graphstreamdgs_references_test");
}
