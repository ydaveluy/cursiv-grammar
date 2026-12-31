// How the prefix of a prefixed name links to its declaration in the same file,
// and what the editor makes of those links.

#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "turtledoc/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<turtledoc::TurtleDocServices,
                       turtledoc::TurtleDocSharedServices>
      language = cursiv::createLspLanguage<
          turtledoc::TurtleDocServices, turtledoc::TurtleDocSharedServices,
          turtledoc::install_core_module, turtledoc::install_lsp_module>();
  const turtledoc::TurtleDocServices& services = language.language;
  const turtledoc::TurtleDocSharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to PrefixDecl or SparqlPrefixDecl named "
         "'" +
         std::string(name) + "'.";
}

void a_prefix_links_to_its_declaration() {
  const World world;
  for (const auto* const text :
       {"@prefix <|ex:|> <urn:e:> .\ne<|>x:s <urn:p> <urn:o> .",
        "PREFIX <|ex:|> <urn:e:>\n<urn:s> <urn:p> \"1\"^^e<|>x:t .",
        "@prefix <|:|> <urn:e:> .\n<urn:s> <|>:p <urn:o> .",
        "@prefix ex: <urn:a:> .\n@prefix <|ex:|> <urn:b:> .\n"
        "<urn:s> <urn:p> ( e<|>x: ) ."})
    ct::expectGoToDefinition(world.services, {.text = text});
  // A prefix declared again is another one.
  for (const auto* const text :
       {"@prefix <|<|>ex:|> <urn:a:> .\n"
        "<|ex:|>a <|ex:|> [ <|ex:|>b <|ex:|>c ] .\n"
        "PREFIX ex: <urn:b:>\nex:d a <urn:o> .",
        "@prefix ex: <urn:a:> .\nex:a a <urn:o> .\n"
        "PREFIX <|ex:|> <urn:b:>\n<|e<|>x:|>d a <|ex:|> ."})
    ct::expectFindReferences(world.services,
                             {.text = text, .includeDeclaration = true});
}

void a_rename_keeps_the_colon() {
  const World world;
  for (const auto& [text, renamed] :
       {std::pair{"@prefix <|at>ex: <urn:a:> .\nex:a ex: ex:b .\n"
                  "@prefix ex: <urn:b:> .\nex:c a ex: .",
                  "@prefix new: <urn:a:> .\nnew:a new: new:b .\n"
                  "@prefix ex: <urn:b:> .\nex:c a ex: ."},
        std::pair{"@prefix ex: <urn:a:> .\nex:a a ex: .\n"
                  "@prefix ex: <urn:b:> .\n<|at>ex:c a ex: .",
                  "@prefix ex: <urn:a:> .\nex:a a ex: .\n"
                  "@prefix new: <urn:b:> .\nnew:c a new: ."},
        std::pair{"PREFIX : <urn:a:>\n<|at>:a : <urn:o> .",
                  "PREFIX new: <urn:a:>\nnew:a new: <urn:o> ."}}) {
    ct::TestWorkspace files(world.shared);
    files.parse({{"file:///a.ttl", text}}, cursiv::kNoCancel);
    files.rename("file:///a.ttl", "at", "new", cursiv::kNoCancel);
    CHECK(files.at("file:///a.ttl").document->textDocument().getText() ==
          renamed);
  }
  ct::expectRename(world.services, {.text = "@prefix e<|>x: <urn:a:> .",
                                    .newName = "a b",
                                    .nameRefused = true});
}

void an_unknown_prefix_is_an_error() {
  const World world;
  const auto result = ct::validationHelper(
      world.services, "@prefix a: <urn:a:> .\nb:s a:p :o .");
  ct::expectError(result, unresolved("b:"), {.offset = 22, .length = 2});
  ct::expectError(result, unresolved(":"), {.offset = 30, .length = 1});
  CHECK(result.diagnostics.size() == 2);
  // A prefix is known only after its declaration.
  const auto early = ct::validationHelper(
      world.services, "a:s <urn:p> <urn:o> .\n@prefix a: <urn:a:> .");
  ct::expectError(early, unresolved("a:"), {.offset = 0, .length = 2});
  CHECK(early.diagnostics.size() == 1);
}

void a_file_sees_its_own_prefixes_only() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.ttl", "@prefix ex: <urn:e:> ."},
               {"file:///two.ttl", "ex:s ex:p ex:o ."}},
              cursiv::kNoCancel, {.validation = true});
  CHECK(files.at("file:///two.ttl").document->diagnostics.size() == 3);
}

void completion_offers_the_prefixes_of_the_file() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///other.ttl", "@prefix other: <urn:o:> ."}},
              cursiv::kNoCancel);
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "@prefix ex: <urn:e:> .\n@prefix : <urn:d:> .\n"
                  "<urn:s> <urn:p> <|> .\n@prefix later: <urn:l:> .",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "ex:"));
            CHECK(ct::offers(list, ":"));
            CHECK(!ct::offers(list, "other:"));
            CHECK(!ct::offers(list, "later:"));
          }});
  // The declaration just before the caret counts.
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "@prefix ex: <urn:e:> .\n<|>",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "ex:"));
          }});
}

void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    ct::expectNoIssues(result);
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_prefix_links_to_its_declaration();
  a_rename_keeps_the_colon();
  an_unknown_prefix_is_an_error();
  a_file_sees_its_own_prefixes_only();
  completion_offers_the_prefixes_of_the_file();
  the_examples_link();
  return ct::report("turtledoc_references_test");
}
