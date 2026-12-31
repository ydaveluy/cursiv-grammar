// How names link, and what the editor makes of those links.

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
#include "scotty/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<scotty::ScottyServices, scotty::ScottySharedServices>
      language = cursiv::createLspLanguage<
          scotty::ScottyServices, scotty::ScottySharedServices,
          scotty::install_core_module, scotty::install_lsp_module>();
  const scotty::ScottyServices& services = language.language;
  const scotty::ScottySharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view kind, std::string_view name) {
  return "Could not resolve reference to " + std::string(kind) + " named '" +
         std::string(name) + "'.";
}

void names_link() {
  const World world;
  ct::expectGoToDefinition(world.services,
                           {.text = "fun <|inc|> n = + n 1\n(<|>inc 1)"});
  ct::expectGoToDefinition(world.services,
                           {.text = "fun f p = (<|>g p)\nfun <|g|> x = x\n1"});
  ct::expectGoToDefinition(world.services,
                           {.text = "fun inc <|n|> = + <|>n 1\n1"});
  ct::expectGoToDefinition(world.services, {.text = "<|a|> = 1\n+ <|>a 1"});
  ct::expectGoToDefinition(world.services,
                           {.text = "fun <|g|> x = x\nfun g y = y\n(<|>g 1)"});
  ct::expectGoToDefinition(world.services,
                           {.text = "x = 1\n<|x|> = 2\n+ <|>x 1"});
  ct::expectGoToDefinition(world.services,
                           {.text = "<|x|> = 1\nx = + <|>x 1\nx"});
  ct::expectFindReferences(
      world.services,
      {.text = "<|<|>x|> = 1\nx = + <|x|> 1\nx", .includeDeclaration = true});
  ct::expectRename(
      world.services,
      {.text = "x = 1\n<|x|> = + x 1\n+ <|<|>x|> 1", .newName = "y"});
}

void an_unknown_name_is_an_error() {
  const World world;
  struct Case {
    std::string text, kind, name;
  };
  const Case cases[] = {
      {"a = b\nb = 2\n+ a b", "VarAssign or Param", "b"},
      {"a = a\n1", "VarAssign or Param", "a"},
      {"a = 3\nfun f x = + x a\n(f a)", "VarAssign or Param", "a"},
      {"(g 1)", "FnDef", "g"},
  };
  for (const Case& c : cases) {
    const auto result = ct::validationHelper(world.services, c.text);
    ct::expectError(result, unresolved(c.kind, c.name));
    CHECK(result.diagnostics.size() == 1);
  }
}

void another_file_stays_out() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.scotty", "fun g x = x\nv = 2\nv"}},
              cursiv::kNoCancel, {.validation = true});
  files.parse({{"file:///two.scotty", "fun f p = (g v)\n+ (g 1) v"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.scotty").document,
                  {.message = unresolved("FnDef", "g")});
  ct::expectIssue(*files.at("file:///two.scotty").document,
                  {.message = unresolved("VarAssign or Param", "v")});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "a = 3\nfun f x = + x <|>\n1",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "x"));
            CHECK(!ct::offers(list, "v"));
          }});
}

void completion_offers_the_variables_above() {
  const World world;
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "a = 1\nb = <|>a\nc = 2\n1",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "a"));
            CHECK(!ct::offers(list, "c"));
          }});
  // The final expression, also after a function.
  for (const char* const text :
       {"bb = 2\n<|>", "a = 1\nbb = 2\n<|>", "a = 1\nbb = a\nfun f x = x\n<|>"})
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text = text,
            .assertion = [](const cursiv::lsp::CompletionList& list) {
              CHECK(ct::offers(list, "bb"));
            }});
}

void the_examples_link() {
  const World world;
  for (const char* const name : {"/example1.scotty"})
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
  completion_offers_the_variables_above();
  return ct::report("scotty_references_test");
}
