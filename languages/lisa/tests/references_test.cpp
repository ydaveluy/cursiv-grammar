// How variables link, and what the editor makes of those links.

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
#include "lisa/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<lisa::LisaServices, lisa::LisaSharedServices> language =
      cursiv::createLspLanguage<lisa::LisaServices, lisa::LisaSharedServices,
                                lisa::install_core_module,
                                lisa::install_lsp_module>();
  const lisa::LisaServices& services = language.language;
  const lisa::LisaSharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Declaration named '" +
         std::string(name) + "'.";
}

void names_link() {
  const World world;
  ct::expectGoToDefinition(
      world.services, {.text = "declare { int <|a|>; } program { <|>a = 1; }"});
  ct::expectGoToDefinition(
      world.services,
      {.text = "declare { int <|a|>; } program { a = 1 + <|>a; }"});
  ct::expectFindReferences(
      world.services,
      {.text = "declare { int <|<|>a|>; } program { <|a|> = <|a|>; }",
       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "declare { int <|a|>; } program { <|<|>a|> = 1; }",
                    .newName = "total"});
}

void an_unknown_name_is_an_error() {
  const World world;
  struct Case {
    std::string text, name;
  };
  const Case cases[] = {
      {"declare { int a; } program { z = a; }", "z"},
      {"declare { int a; } program { a = z; }", "z"},
  };
  for (const Case& c : cases) {
    const auto result = ct::validationHelper(world.services, c.text);
    ct::expectError(result, unresolved(c.name));
    CHECK(result.diagnostics.size() == 1);
  }
}

void another_file_stays_out() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.lisa", "declare { int z; } program { z = 1; }"}},
              cursiv::kNoCancel, {.validation = true});
  files.parse({{"file:///two.lisa", "declare { int a; } program { a = z; }"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.lisa").document,
                  {.message = unresolved("z")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "declare { int a; } program { a = <|>; }",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "a"));
            CHECK(!ct::offers(list, "z"));
          }});
}

void the_examples_link() {
  const World world;
  for (const char* const name : {"/automata.lisa", "/example1.lisa"})
    CHECK(ct::validationHelper(
              world.services,
              ct::readFile(std::string(CURSIV_EXAMPLE_DIR) + name))
              .diagnostics.empty());
}

}  // namespace

int main() {
  ct::countExpectations();
  names_link();
  an_unknown_name_is_an_error();
  another_file_stays_out();
  the_examples_link();
  return ct::report("lisa_references_test");
}
