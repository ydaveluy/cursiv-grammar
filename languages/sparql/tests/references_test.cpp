// How the prefix of a prefixed name links to its PREFIX declaration, and what
// the editor makes of those links.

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
#include "sparql/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<sparql::SparqlServices, sparql::SparqlSharedServices>
      language = cursiv::createLspLanguage<
          sparql::SparqlServices, sparql::SparqlSharedServices,
          sparql::install_core_module, sparql::install_lsp_module>();
  const sparql::SparqlServices& services = language.language;
  const sparql::SparqlSharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to PrefixDecl named '" +
         std::string(name) + "'.";
}

void a_prefix_links_to_its_declaration() {
  const World world;
  for (const auto* const text :
       {"PREFIX <|ex:|> <urn:e:> SELECT * { e<|>x:s <urn:p> ?o }",
        "PREFIX <|:|> <urn:e:> ASK { <urn:s> <|>:p ?o }",
        "PREFIX <|ex:|> <urn:e:> SELECT * { ?s ?p \"1\"^^e<|>x:t }",
        "PREFIX <|ex:|> <urn:e:> SELECT * { ?s ?p ?o FILTER(e<|>x:f(?o)) }"})
    ct::expectGoToDefinition(world.services, {.text = text});
  ct::expectFindReferences(
      world.services,
      {.text = "PREFIX <|<|>ex:|> <urn:e:>\n"
               "SELECT ?s FROM <|ex:|>g\n"
               "WHERE { GRAPH <|ex:|> { ?s <|e<|>x:|>p [ <|ex:|>q ?o ] } }\n"
               "ORDER BY <|ex:|>f(?s)",
       .includeDeclaration = true});
}

void a_rename_keeps_the_colon() {
  const World world;
  for (const auto& [text, renamed] :
       {std::pair{"PREFIX ex: <urn:e:> ASK { <|at>ex:a ex: ex:b }",
                  "PREFIX new: <urn:e:> ASK { new:a new: new:b }"},
        std::pair{"PREFIX <|at>: <urn:e:> ASK { :a : ?o }",
                  "PREFIX new: <urn:e:> ASK { new:a new: ?o }"}}) {
    ct::TestWorkspace files(world.shared);
    files.parse({{"file:///a.rq", text}}, cursiv::kNoCancel);
    files.rename("file:///a.rq", "at", "new", cursiv::kNoCancel);
    CHECK(files.at("file:///a.rq").document->textDocument().getText() ==
          renamed);
  }
  ct::expectRename(world.services, {.text = "PREFIX e<|>x: <urn:e:> ASK {}",
                                    .newName = "a b",
                                    .nameRefused = true});
}

void an_unknown_prefix_is_an_error() {
  const World world;
  const auto result = ct::validationHelper(
      world.services, "PREFIX a: <urn:a:> ASK { b:s a:p :o }");
  ct::expectError(result, unresolved("b:"), {.offset = 25, .length = 2});
  ct::expectError(result, unresolved(":"), {.offset = 33, .length = 1});
  CHECK(result.diagnostics.size() == 2);
}

void a_query_sees_its_own_prefixes_only() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.rq", "PREFIX ex: <urn:e:> ASK {}"},
               {"file:///two.rq", "ASK { ex:s ex:p ex:o }"}},
              cursiv::kNoCancel, {.validation = true});
  CHECK(files.at("file:///two.rq").document->diagnostics.size() == 3);
}

void completion_offers_the_prefixes_of_the_query() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///other.rq", "PREFIX other: <urn:o:> ASK {}"}},
              cursiv::kNoCancel);
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "PREFIX ex: <urn:e:> PREFIX : <urn:d:>\n"
                  "ASK { <urn:s> <urn:p> <|> }",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "ex:"));
            CHECK(ct::offers(list, ":"));
            CHECK(!ct::offers(list, "other:"));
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
  a_query_sees_its_own_prefixes_only();
  completion_offers_the_prefixes_of_the_query();
  the_examples_link();
  return ct::report("sparql_references_test");
}
