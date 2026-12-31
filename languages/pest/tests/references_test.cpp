// How rule names link: to the rules of the same grammar first, then to the
// built-in ones, and what the editor makes of those links.

#include <algorithm>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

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
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "pest/LspModule.hpp"
#include "pest/ast.hpp"
#include "pest/workspace/PestWorkspaceManager.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<pest::PestServices, pest::PestSharedServices> language =
      cursiv::createLspLanguage<pest::PestServices, pest::PestSharedServices,
                                pest::install_core_module,
                                pest::install_lsp_module>();
  const pest::PestServices& services = language.language;
  const pest::PestSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to RuleDecl named '" + std::string(name) +
         "'.";
}

// Checks which document declares the rule that the first term names; an empty
// `uri` stands for the same document.
void expect_target(const World& world, std::string text, std::string_view uri) {
  const auto document = ct::parseHelper(world.services, std::move(text));
  const auto* const root = document->parseResult.valueAs<pest::ast::Document>();
  REQUIRE(root && !root->rules.empty());
  const auto* const reference = cursiv::ast_cast<pest::ast::RuleRef>(
      root->rules[0]->expression->alternatives[0]->terms[0]->item);
  REQUIRE(reference && reference->rule.get());
  CHECK(reference->rule->getDocument()->uri ==
        (uri.empty() ? document->uri : uri));
}

void a_rule_links_to_its_declaration() {
  const World world;
  ct::expectGoToDefinition(
      world.services,
      {.text =
           "a = { b ~ di<|>git }\nb = { \"b\" }\n<|digit|> = { '0'..'9' }\n"});
  ct::expectFindReferences(
      world.services,
      {.text = "a = { <|<|>digit|>+ ~ (\".\" ~ PUSH(<|digit|>))? }\n"
               "<|digit|> = { '0'..'9' }\n",
       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "a = { <|di<|>git|>+ ~ !<|digit|> }\n"
                            "<|digit|> = { '0'..'9' }\n",
                    .newName = "number"});
}

void an_unknown_rule_is_reported_once() {
  const World world;
  const auto result =
      ct::validationHelper(world.services, "a = { missing ~ a }");
  ct::expectError(result, unresolved("missing"), {.offset = 6, .length = 7});
  CHECK(result.diagnostics.size() == 1);
  CHECK(ct::validationHelper(world.services, "a = { PUSH_a }")
            .diagnostics.size() == 1);
}

void the_built_in_rules_are_known() {
  const World world;
  for (const auto* const name : {"ANY", "SOI", "PEEK", "ASCII_DIGIT", "HAN"})
    expect_target(world, std::string("a = { ") + name + " }",
                  pest::kLibraryUri);
  // A grammar may declare a Unicode rule again: its own comes first.
  expect_target(world, "a = { HAN }\nHAN = { \"han\" }", {});

  const auto library = world.shared.documents->getDocument(pest::kLibraryUri);
  REQUIRE(library);
  CHECK(library->diagnostics.empty());
  CHECK(library->parseResult.valueAs<pest::ast::Document>()->rules.size() ==
        278);
}

void a_grammar_ignores_the_rules_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.pest", "digit = { '0'..'9' }"},
               {"file:///two.pest", "a = { digit }"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.pest").document,
                  {.message = unresolved("digit")});
}

void completion_offers_the_rules_in_scope() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///other.pest", "elsewhere = { \"a\" }"}},
              cursiv::kNoCancel);
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "a = { <|> }\ndigit = { '0'..'9' }\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "digit"));
            CHECK(ct::offers(list, "ASCII_DIGIT"));
            CHECK(!ct::offers(list, "elsewhere"));
          }});
}

// dot.pest names seven rules that it never declares.
void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    std::vector<std::string> messages;
    for (const auto& diagnostic : result.diagnostics)
      messages.push_back(diagnostic.message);
    std::ranges::sort(messages);
    messages.erase(std::ranges::unique(messages).begin(), messages.end());

    std::vector<std::string> expected;
    if (entry.path().filename() == "dot.pest")
      for (const auto* const name :
           {"digraph", "edge", "graph", "id_eq", "node", "strict", "subgraph"})
        expected.push_back(unresolved(name));
    CHECK(messages == expected);
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_rule_links_to_its_declaration();
  an_unknown_rule_is_reported_once();
  the_built_in_rules_are_known();
  a_grammar_ignores_the_rules_of_other_files();
  completion_offers_the_rules_in_scope();
  the_examples_link();
  return ct::report("pest_references_test");
}
