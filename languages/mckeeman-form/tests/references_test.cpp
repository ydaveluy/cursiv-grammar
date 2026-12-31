// How rule names link, and what the editor makes of those links.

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
#include "mckeemanform/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<mckeemanform::MckeemanFormServices,
                       mckeemanform::MckeemanFormSharedServices>
      language =
          cursiv::createLspLanguage<mckeemanform::MckeemanFormServices,
                                    mckeemanform::MckeemanFormSharedServices,
                                    mckeemanform::install_core_module,
                                    mckeemanform::install_lsp_module>();
  const mckeemanform::MckeemanFormServices& services = language.language;
  const mckeemanform::MckeemanFormSharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Production named '" +
         std::string(name) + "'.";
}

void names_link() {
  const World world;
  ct::expectGoToDefinition(
      world.services, {.text = "root\n    <|>item\n\n<|item|>\n    'a'\n"});
  ct::expectFindReferences(
      world.services, {.text = "<|<|>item|>\n    'a'\n    <|item|> <|item|>\n",
                       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "root\n    <|<|>item|>\n\n<|item|>\n    'a'\n",
                    .newName = "atom"});
}

void an_unknown_name_is_an_error() {
  const World world;
  const auto result = ct::validationHelper(world.services, "root\n    ws\n");
  ct::expectError(result, unresolved("ws"));
  CHECK(result.diagnostics.size() == 1);
}

void another_file_stays_out() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.mckeemanform", "ws\n    ' '\n"}},
              cursiv::kNoCancel, {.validation = true});
  files.parse({{"file:///two.mckeemanform", "root\n    ws\n"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.mckeemanform").document,
                  {.message = unresolved("ws")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "root\n    <|>\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "root"));
            CHECK(!ct::offers(list, "ws"));
          }});
}

void the_examples_link() {
  const World world;
  for (const char* const name :
       {"/json.mckeemanform", "/mckeeman.mckeemanform", "/script.mckeemanform"})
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
  return ct::report("mckeemanform_references_test");
}
