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
#include "lolcode/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<lolcode::LolcodeServices, lolcode::LolcodeSharedServices>
      language = cursiv::createLspLanguage<
          lolcode::LolcodeServices, lolcode::LolcodeSharedServices,
          lolcode::install_core_module, lolcode::install_lsp_module>();
  const lolcode::LolcodeServices& services = language.language;
  const lolcode::LolcodeSharedServices& shared = *language.shared;
};

std::string program(std::string_view body) {
  return "HAI 1.2\n" + std::string(body) + "\nKTHXBYE\n";
}

std::string unresolved(
    std::string_view name,
    std::string_view types = "Declaration or Variable or FuncDecl") {
  return "Could not resolve reference to " + std::string(types) + " named '" +
         std::string(name) + "'.";
}

void a_name_links_to_its_declaration() {
  const World world;
  for (const auto* const body :
       {"I HAS A <|x|>\nVISIBLE <|>x", "I HAS A <|x|>\n<|>x R 1",
        "I HAS A <|x|>\nGIMMEH <|>x", "I HAS A <|x|>\n<|>x IS NOW A NUMBR",
        "HOW IZ I f YR <|p|>\nFOUND YR <|>p\nIF U SAY SO",
        "IM IN YR l UPPIN YR <|i|>\nVISIBLE <|>i\nIM OUTTA YR l",
        "HOW IZ I <|f|> YR p\nIF U SAY SO\n<|>f 1 MKAY?",
        "HOW IZ I <|f|> YR p\nIF U SAY SO\nVISIBLE I IZ <|>f YR 1 MKAY",
        "HOW IZ I <|f|> YR p\nIF U SAY SO\n"
        "IM IN YR l <|>f YR i\nGTFO\nIM OUTTA YR l",
        "HOW IZ I <|f|> YR p\nIF U SAY SO\nIM IN YR l <|>f YR i\n"
        "HOW IZ I f YR q\nIF U SAY SO\nIM OUTTA YR l",
        // A function sees the names around it, after its own.
        "I HAS A <|x|>\nHOW IZ I g\nVISIBLE <|>x\nIF U SAY SO",
        // A function body runs later, so it may name what comes below it.
        "HOW IZ I g\nVISIBLE <|>x\nIF U SAY SO\nI HAS A <|x|>",
        "HOW IZ I g\nI IZ <|>h MKAY\nIF U SAY SO\n"
        "HOW IZ I <|h|>\nIF U SAY SO",
        "HOW IZ I <|g|>\nI IZ <|>g MKAY\nIF U SAY SO",
        // A declaration below, or being written, does not hide an outer one.
        "I HAS A <|x|>\nO RLY?\nYA RLY\nVISIBLE <|>x\nI HAS A x\nOIC",
        "I HAS A <|x|>\nO RLY?\nYA RLY\nI HAS A x ITZ SUM OF <|>x AN 1\nOIC",
        "I HAS A x\nO RLY?\nYA RLY\nI HAS A <|x|>\nVISIBLE <|>x\nOIC",
        "I HAS A x\nHOW IZ I g YR <|x|>\nVISIBLE <|>x\nIF U SAY SO",
        // A branch does not see the names of another one.
        "I HAS A <|y|>\nO RLY?\nYA RLY\nI HAS A y\nNO WAI\n<|>y R 2\nOIC",
        "I HAS A <|y|>\nO RLY?\nYA RLY\nI HAS A y\nMEBBE WIN\n<|>y R 2\nOIC",
        "I HAS A <|y|>\nO RLY?\nYA RLY\nGTFO\nMEBBE WIN\nI HAS A y\n"
        "NO WAI\n<|>y R 2\nOIC",
        "I HAS A <|y|>\nWTF?\nOMG 1\nVISIBLE <|>y\nOMGWTF\nI HAS A y\nOIC"})
    ct::expectGoToDefinition(world.services, {.text = program(body)});
}

void uses_are_found_and_renamed() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = program("I HAS A <|<|>x|>\n<|x|> R SUM OF <|x|> AN 1"),
       .includeDeclaration = true});
  ct::expectRename(
      world.services,
      {.text = program("HOW IZ I <|f|> YR p\nIF U SAY SO\n<|<|>f|> 1 MKAY?"),
       .newName = "g"});
}

void an_unknown_name_is_a_warning() {
  const World world;
  struct Case {
    std::string_view body;
    std::string message;
  };
  for (const auto& [body, message] :
       {Case{"VISIBLE q", unresolved("q")},
        Case{"f 1 MKAY?", unresolved("f", "FuncDecl")},
        // A name is declared above its uses.
        Case{"VISIBLE x\nI HAS A x", unresolved("x")},
        Case{"I HAS A x ITZ x", unresolved("x")},
        Case{"I IZ h MKAY\nHOW IZ I h\nIF U SAY SO",
             unresolved("h", "FuncDecl")},
        Case{"HOW IZ I g\nVISIBLE y\nI HAS A y\nIF U SAY SO", unresolved("y")},
        // Parameters, loop variables and block names end with their block.
        Case{"HOW IZ I g YR p\nIF U SAY SO\nVISIBLE p", unresolved("p")},
        Case{"IM IN YR l UPPIN YR i\nGTFO\nIM OUTTA YR l\nVISIBLE i",
             unresolved("i")},
        Case{"O RLY?\nYA RLY\nI HAS A y\nOIC\nVISIBLE y", unresolved("y")}}) {
    const auto result = ct::validationHelper(world.services, program(body));
    ct::expectWarning(result, message);
    CHECK(result.diagnostics.size() == 1);
  }
  CHECK(ct::validationHelper(world.services, program("VISIBLE IT"))
            .diagnostics.empty());
  // `AN` between the arguments of `VISIBLE` is no name.
  CHECK(
      ct::validationHelper(
          world.services, program("I HAS A x\nVISIBLE \"x is \" AN x AN \"!\""))
          .diagnostics.empty());
}

void completion_offers_the_names_in_scope() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///other.lol", program("I HAS A elsewhere")}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = program("I HAS A x\nHOW IZ I f YR p\nIF U SAY SO\n"
                          "VISIBLE <|>"),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "x"));
            CHECK(ct::offers(list, "f"));
            CHECK(!ct::offers(list, "p"));
            CHECK(!ct::offers(list, "elsewhere"));
          }});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = program("I HAS A x ITZ SUM OF <|> AN 1\nI HAS A y"),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(!ct::offers(list, "x"));
            CHECK(!ct::offers(list, "y"));
          }});
  // The line after a declaration.
  for (const auto* const body : {"I HAS A x ITZ 1\n<|>", "I HAS A x\n<|>"})
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text = program(body),
            .assertion = [](const cursiv::lsp::CompletionList& list) {
              CHECK(ct::offers(list, "x"));
            }});
  files.parse({{"file:///two.lol", program("VISIBLE elsewhere")}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.lol").document,
                  {.message = unresolved("elsewhere")});
}

void the_examples_link() {
  const World world;
  for (const auto* const path :
       {CURSIV_EXAMPLE_DIR "/hai.lol", CURSIV_TEST_DIR "/data/full.lol"})
    CHECK(ct::validationHelper(world.services, ct::readFile(path))
              .diagnostics.empty());
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_its_declaration();
  uses_are_found_and_renamed();
  an_unknown_name_is_a_warning();
  completion_offers_the_names_in_scope();
  the_examples_link();
  return ct::report("lolcode_references_test");
}
