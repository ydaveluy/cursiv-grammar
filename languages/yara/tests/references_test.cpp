// How `$a`, `#a`, `@a` and `!a` link to the strings of their rule, how a name
// in a condition links to a rule or a loop variable, and what the editor makes
// of those links.

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/WorkspaceManager.hpp"
#include "yara/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<yara::YaraServices, yara::YaraSharedServices> language =
      cursiv::createLspLanguage<yara::YaraServices, yara::YaraSharedServices,
                                yara::install_core_module,
                                yara::install_lsp_module>();
  const yara::YaraServices& services = language.language;
  const yara::YaraSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to StringDef named '" +
         std::string(name) + "'.";
}

std::vector<std::string> messages(const World& world, std::string text) {
  std::vector<std::string> found;
  for (const auto& diagnostic :
       ct::validationHelper(world.services, std::move(text)).diagnostics)
    found.push_back(diagnostic.message);
  return found;
}

void every_form_links_to_its_string() {
  const World world;
  for (const auto* const use :
       {"$<|>a", "#<|>a", "@<|>a[1]", "!<|>a", "$<|>a at 0", "#<|>a in (0..9)",
        "any of ($<|>a, $b)", "for any of ($<|>a) : ($)"})
    ct::expectGoToDefinition(
        world.services,
        {.text = "rule r { strings: $<|a|> = \"x\" $b = \"y\" condition: " +
                 std::string(use) + " and $b }"});
  // A string may be named like a keyword.
  for (const std::string name : {"at", "in", "and", "of", "true", "1"})
    CHECK(messages(world, "rule r { strings: $" + name +
                              " = \"x\" condition: $" + name + " and #" + name +
                              " == 1 }")
              .empty());
  ct::expectFindReferences(
      world.services,
      {.text = "rule r { strings: $<|<|>a|> = \"x\" condition: $<|a|> or "
               "#<|a|> > 1 or all of ($<|a|>) }",
       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "rule r { strings: $<|a|> = \"x\" condition: "
                            "$<|<|>a|> or @<|a|> == 0 }\n"
                            "rule s { strings: $a = \"x\" condition: $a }",
                    .newName = "key"});
}

void an_unknown_string_is_an_error() {
  const World world;
  for (const auto* const condition : {"$b", "#b == 1", "any of ($a, $b)"})
    CHECK(messages(world, "rule r { strings: $a = \"x\" condition: $a or " +
                              std::string(condition) + " }") ==
          std::vector{unresolved("b")});
  // Another rule's strings are not seen, and case counts.
  CHECK(messages(world,
                 "rule r { strings: $a = \"x\" condition: $a }\n"
                 "rule s { condition: $a }") == std::vector{unresolved("a")});
  CHECK(messages(world, "rule r { strings: $a = \"x\" condition: $a or $A }") ==
        std::vector{unresolved("A")});
}

// Patterns and `$` alone are not names.
void patterns_and_anonymous_strings_stay_quiet() {
  const World world;
  for (const auto* const condition :
       {"any of ($*)", "any of ($z*)", "any of them", "any of (rr*)",
        "for any of them : ($ and # > 0 and @[1] == 0 and ! == 1)",
        "any of ($)", "any of ($a*, $)", "for any of ($a*, $) : ($)"})
    CHECK(messages(world, "rule r { strings: $ = \"x\" condition: " +
                              std::string(condition) + " }")
              .empty());
  CHECK(messages(world,
                 "rule r { strings: $ = \"x\" condition: any of them "
                 "at @ }") ==
        std::vector<std::string>{
            "An anonymous string reference requires a for-of loop"});
}

void anonymous_strings_are_not_names() {
  const World world;
  CHECK(
      messages(world,
               "rule r { strings: $ = \"x\" $ = \"y\" condition: any of them }")
          .empty());
  CHECK(messages(world,
                 "rule s { condition: true }\n"
                 "rule r { strings: $a = \"x\" condition: any of (s, $a) }") ==
        std::vector<std::string>{
            "An of-set cannot mix rule and string identifiers"});
}

void completion_offers_the_strings_of_the_rule() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///other.yar",
        "rule o { strings: $elsewhere = \"x\" condition: $elsewhere }"}},
      cursiv::kNoCancel);
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "rule s { strings: $b = \"x\" condition: $b }\n"
                  "rule r { strings: $a = \"x\" condition: $<|> }",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "a"));
            CHECK(!ct::offers(list, "b"));
            CHECK(!ct::offers(list, "elsewhere"));
          }});
}

void a_name_links_to_its_rule() {
  const World world;
  for (const auto* const use :
       {"<|>abc and filesize < 10", "any of (<|>abc, c)", "not <|>abc",

        "for any i in (1..<|>abc) : (i > 0)"})
    ct::expectGoToDefinition(
        world.services,
        {.text =
             "rule <|abc|> { condition: true }\nrule c { condition: true }\n"
             "rule d { condition: " +
             std::string(use) + " }"});
  ct::expectFindReferences(
      world.services,
      {.text = "rule <|<|>abc|> { condition: true }\n"
               "rule c { condition: <|abc|> and any of (<|abc|>, c) }\n"
               "rule d { condition: for any abc in (1..3) : (abc > 0) }",
       .includeDeclaration = true});
  for (const auto* const text :
       {"rule <|<|>abc|> { condition: true }\n"
        "rule c { condition: <|abc|> or any of (<|abc|>) }",
        "rule <|abc|> { condition: true }\n"
        "rule c { condition: <|<|>abc|> or any of (<|abc|>) }"})
    ct::expectRename(world.services, {.text = text, .newName = "key"});
}

void a_loop_variable_hides_a_rule() {
  const World world;
  for (const auto* const loop :
       {"for any <|i|> in (1..3) : (<|>i > 0)",
        "for any k, <|i|> in pe.version_info : (k == <|>i)",
        "for any <|i|> in (1..3) : (for any j in (1..3) : (<|>i == j))"})
    ct::expectGoToDefinition(
        world.services,
        {.text = "rule i { condition: true }\nrule d { condition: " +
                 std::string(loop) + " }"});
  // The loop ends the variable, and a rule set never names one.
  for (const auto* const use : {"(for any i in (1..3) : (true)) and <|>i",
                                "for any i in (1..3) : (any of (<|>i))"})
    ct::expectGoToDefinition(
        world.services,
        {.text = "rule <|i|> { condition: true }\nrule d { condition: " +
                 std::string(use) + " }"});
  ct::expectRename(
      world.services,
      {.text = "rule i { condition: true }\n"
               "rule d { condition: for any <|i|> in (1..3) : (<|<|>i|> > 0) "
               "and i }",
       .newName = "n"});
}

// A rule may have the name of a module, and is never the object of a `.`.
void a_rule_is_not_an_object() {
  const World world;
  ct::expectRename(
      world.services,
      {.text = "rule <|<|>pe|> { condition: true }\n"
               "rule d { condition: <|pe|> and pe.is_pe and pe[0] == 1 and "
               "pe(1) }",
       .newName = "key"});
}

// YARA knows a rule from its header down, its own condition included.
void a_rule_declared_below_is_hidden() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///unrelated.yar", "rule below { condition: true }"}},
              cursiv::kNoCancel);
  for (const auto* const use : {"<|>below", "any of (<|>below)"})
    ct::expectGoToDefinition(
        world.services, {.text = "rule d { condition: " + std::string(use) +
                                 " }\nrule below { condition: true }",
                         .rangeIndex = std::vector<std::size_t>{}});
  ct::expectGoToDefinition(world.services,
                           {.text = "rule <|own|> { condition: <|>own }"});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "rule above { condition: true }\n"
                  "rule d { condition: <|> }\nrule below { condition: true }",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "above"));
            CHECK(ct::offers(list, "d"));
            CHECK(!ct::offers(list, "below"));
          }});
}

// An included file is read in place, so its rules win over those of others.
void a_rule_of_an_included_file_wins() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///w/a_unrelated.yar", "rule helper { condition: true }"},
       {"file:///w/lib/inc.yar", "rule <|in:helper|> { condition: false }"},
       {"file:///w/z_unrelated.yar", "rule helper { condition: true }"},
       {"file:///w/main.yar",
        "include \"./lib/inc.yar\"\n"
        "rule d { condition: <|in>helper }"},
       {"file:///w/sub/main.yar",
        "include \"../lib/inc.yar\"\n"
        "rule e { condition: <|in>helper }"}},
      cursiv::kNoCancel, {.validation = true});
  for (const auto* const file :
       {"file:///w/main.yar", "file:///w/sub/main.yar"})
    files.expectDefinition(file, "in", cursiv::kNoCancel);

  // An included file that appears later is seen too.
  files.parse({{"file:///x/a.yar", "rule late { condition: true }"},
               {"file:///x/main.yar",
                "include \"late.yar\"\nrule d { condition: <|at>late }"}},
              cursiv::kNoCancel, {.validation = true});
  files.parse({{"file:///x/late.yar", "rule <|at:late|> { condition: true }"}},
              cursiv::kNoCancel, {.validation = true});
  files.expectDefinition("file:///x/main.yar", "at", cursiv::kNoCancel);
}

// An external variable, a module or a misspelt rule.
void an_unknown_name_is_quiet() {
  const World world;
  for (const auto* const condition :
       {"ext_var", "pe.number_of_sections > 0", "math.entropy(0, 1) > 7",
        "any of (nope, other*)", "for any s in pe.sections : (s.name == x)"})
    CHECK(messages(world, "import \"pe\" rule r { condition: " +
                              std::string(condition) + " }")
              .empty());
}

void a_rule_of_another_file_links() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///a.yar",
                "rule <|one:abc|> { condition: true }\n"
                "rule <|two:def|> { condition: true }"},
               {"file:///b.yar",
                "rule c { condition: <|one>abc and any of (<|two>def) }"}},
              cursiv::kNoCancel, {.validation = true});
  for (const auto* const label : {"one", "two"})
    files.expectDefinition("file:///b.yar", label, cursiv::kNoCancel);
}

void completion_offers_rules_and_loop_variables() {
  const World world;
  for (const auto* const condition : {"<|>", "any of (<|>"})
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text = "rule abc { condition: true }\n"
                    "rule d { strings: $s = \"x\" condition: " +
                    std::string(condition) + " }",
            .assertion = [](const cursiv::lsp::CompletionList& list) {
              CHECK(ct::offers(list, "abc"));
              CHECK(!ct::offers(list, "s"));
            }});
  for (const bool inSet : {false, true})
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text =
                std::string("rule abc { condition: true }\n"
                            "rule d { condition: for any item in (1..3) : (") +
                (inSet ? "any of (<|>))" : "<|> > 0)") + " }",
            .assertion = [inSet](const cursiv::lsp::CompletionList& list) {
              CHECK(ct::offers(list, "abc"));
              CHECK(ct::offers(list, "item") != inSet);
            }});
}

// test.yar uses `$b` in rules that do not declare it, which YARA refuses.
void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    auto found = messages(world, ct::readFile(entry.path().string()));
    std::erase_if(found, [](const std::string& message) {
      return !message.starts_with("Could not resolve");
    });
    CHECK(found ==
          std::vector<std::string>(
              entry.path().filename() == "test.yar" ? 3 : 0, unresolved("b")));
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  every_form_links_to_its_string();
  an_unknown_string_is_an_error();
  patterns_and_anonymous_strings_stay_quiet();
  anonymous_strings_are_not_names();
  completion_offers_the_strings_of_the_rule();
  a_name_links_to_its_rule();
  a_loop_variable_hides_a_rule();
  a_rule_is_not_an_object();
  a_rule_declared_below_is_hidden();
  a_rule_of_an_included_file_wins();
  an_unknown_name_is_quiet();
  a_rule_of_another_file_links();
  completion_offers_rules_and_loop_variables();
  the_examples_link();
  return ct::report("yara_references_test");
}
