// What a bare name links to: a declaration of the file, a variable of a loop or
// a parameter of a function or a lambda.

#include <filesystem>

#include "bicep/LspModule.hpp"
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

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<bicep::BicepServices, bicep::BicepSharedServices>
      language = cursiv::createLspLanguage<
          bicep::BicepServices, bicep::BicepSharedServices,
          bicep::install_core_module, bicep::install_lsp_module>();
  const bicep::BicepServices& services = language.language;
};

void every_kind_of_name_links() {
  const World world;
  for (const auto* const text : {
           "param <|size|> int\nvar x = si<|>ze\n",
           "var x = <|>later\nvar <|later|> = 1\n",
           "resource <|stg|> 'a@1' = {}\nvar x = st<|>g.id\n",
           "module <|net|> 'n.bicep' = {}\nvar x = n<|>et.outputs.id\n",
           "func f(<|a|> string) string => '${<|>a}'\n",
           "var i = 1\nvar x = [for <|i|> in [1]: <|>i]\n",
           "var x = [for (item, <|i|>) in [1]: {a: <|>i}]\n",
           "var x = map([1], <|v|> => <|>v)\n",
           "var x = map([1], (a, <|b|>) => a + <|>b)\n",
           "param <|item|> array\nvar x = [for item in it<|>em: item]\n",
       })
    ct::expectGoToDefinition(world.services, {.text = text});
  ct::expectFindReferences(
      world.services, {.text = "param <|p|> int\nvar a = <|p|> + <|<|>p|>\n"
                               "output o int = map([1], p => p)[<|p|>]\n",
                       .includeDeclaration = true});
}

void rename_keeps_to_the_name() {
  const World world;
  ct::expectRename(
      world.services,
      {.text = "var <|n|> = 1\nvar a = <|<|>n|> + 1\nvar b = {n: <|n|>}\n"
               "var c = [for n in [1]: n]\n",
       .newName = "m"});
  ct::expectRename(world.services,
                   {.text = "var x = map([1], (<|v|>, i) => <|v<|>|> + i)\n",
                    .newName = "w"});
}

void unknown_names_are_errors() {
  const World world;
  const auto result = ct::validationHelper(
      world.services,
      "func f(a string) string => a\nvar x = a\nvar y = [for i in [1]: i]\n"
      "var z = i\n");
  CHECK(result.diagnostics.size() == 2);
  ct::expectError(result,
                  "The name \"a\" does not exist in the current context.",
                  {.offset = 37, .length = 1});
  // The body of a `func` reads variables, not parameters or modules.
  CHECK(ct::validationHelper(world.services,
                             "param p string\nmodule m 'm.bicep' = {}\n"
                             "var v = p\nfunc f() string => '${p}${m}${v}'\n")
            .diagnostics.size() == 2);
}

void names_of_bicep_and_of_imports_are_known() {
  const World world;
  CHECK(ct::validationHelper(
            world.services,
            "extension kubernetes\n"
            "extension microsoftGraph\n"
            "import 'graph@1' as graph\n"
            "import {one, two as three} from 'x.bicep'\n"
            "import * as all from 'y.bicep'\n"
            "@sys.description('d')\n"
            "var x = [az.id, sys.one, this.id, graph.id, one, three, all.id]\n"
            "output d object = kubernetes.foo\noutput e object = "
            "microsoftGraph\n")
            .diagnostics.empty());
  CHECK(ct::validationHelper(world.services,
                             "import {two as three} from 'x.bicep'\n"
                             "var x = two\n")
            .diagnostics.size() == 1);
}

void another_file_stays_out() {
  const World world;
  ct::TestWorkspace files(*world.language.shared);
  files.parse({{"file:///one.bicep", "var elsewhere = 1\n"},
               {"file:///two.bicep", "var a = elsewhere\n"}},
              cursiv::kNoCancel, {.validation = true});
  CHECK(files.at("file:///two.bicep").document->diagnostics.size() == 1);
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "param size int\nvar x = [for item in [1]: <|>]\n",
          .assertion = [](const auto& list) {
            CHECK(ct::offers(list, "size"));
            CHECK(ct::offers(list, "item"));
            CHECK(!ct::offers(list, "elsewhere"));
          }});
}

// outputDecl, moduleDecl and importDecl are snippets whose names are declared
// nowhere.
void the_examples_link() {
  const World world;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto name = entry.path().filename().string();
    const std::size_t unknown = name == "outputDecl.bicep"   ? 7
                                : name == "moduleDecl.bicep" ? 1
                                : name == "importDecl.bicep" ? 1
                                                             : 0;
    CHECK(ct::validationHelper(world.services,
                               ct::readFile(entry.path().string()))
              .diagnostics.size() == unknown);
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  every_kind_of_name_links();
  rename_keeps_to_the_name();
  unknown_names_are_errors();
  names_of_bicep_and_of_imports_are_known();
  another_file_stays_out();
  the_examples_link();
  return ct::report("bicep_references_test");
}
