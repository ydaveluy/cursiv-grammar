// How rule calls and type names link, in one grammar and through its imports,
// and what the editor makes of those links.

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
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/WorkspaceManager.hpp"
#include "langium/LspModule.hpp"
#include "langium/ast.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<langium::LangiumServices, langium::LangiumSharedServices>
      language = cursiv::createLspLanguage<
          langium::LangiumServices, langium::LangiumSharedServices,
          langium::install_core_module, langium::install_lsp_module>();
  const langium::LangiumServices& services = language.language;
  const langium::LangiumSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

constexpr std::string_view kTypes =
    "Interface or Type or InferredType or AbstractParserRule";

std::string unresolved(std::string_view kind, std::string_view name) {
  return "Could not resolve reference to " + std::string(kind) + " named '" +
         std::string(name) + "'.";
}

std::vector<std::string> messages(const World& world, std::string text) {
  std::vector<std::string> found;
  for (const auto& diagnostic :
       ct::validationHelper(world.services, std::move(text)).diagnostics)
    found.push_back(diagnostic.message);
  return found;
}

void every_call_and_type_name_links() {
  const World world;
  for (const auto* const text :
       {"entry A: <|>B;\n<|B|>: 'b';",
        "entry A hidden(<|>W): 'a';\n"
        "hidden terminal <|W|>: ' ';",
        "terminal A: <|>B;\nterminal <|B|>: 'b';",
        "entry A: x=[<|>B];\n<|B|>: 'b';",
        "entry A: x=[<|>T];\ninterface <|T|> {}",
        "type <|T|> = 'a';\nentry A returns <|>T: 'a';",
        "interface I extends <|>J {}\ninterface <|J|> {}",
        "interface I { p: <|>J }\ninterface <|J|> {}",
        "entry A: x=[<|>T];\nB infers <|T|>: 'b';",
        "entry A: {infer <|T|>} 'a';\nB: x=[<|>T];",
        "entry A: {<|>I} 'a';\ninterface <|I|> {}",
        "grammar G\nentry A: <|>B;\ninfix <|B|> on C: '+';\nC: 'c';"})
    ct::expectGoToDefinition(world.services, {.text = text});
}

// A rule that returns another type declares no type of its own name, and a
// call never names a type.
void a_name_links_to_its_own_kind() {
  const World world;
  CHECK(messages(world, "entry A: x=[B];\nB returns T: 'b';\ninterface T {}") ==
        std::vector{unresolved(kTypes, "B")});
  CHECK(messages(world, "entry A: x=[B];\nB returns string: 'b';") ==
        std::vector{unresolved(kTypes, "B")});
  CHECK(messages(world, "entry A: x=[B];\nB infers T: 'b';") ==
        std::vector{unresolved(kTypes, "B")});
  CHECK(messages(world, "entry A: T;\ninterface T {}") ==
        std::vector{unresolved("AbstractRule", "T")});
  CHECK(messages(world, "entry A: 'a';\nterminal B: A;") ==
        std::vector{unresolved("TerminalRule", "A")});
}

// Every `infers T` declares the same type.
void an_inferred_type_has_several_declarations() {
  const World world;
  ct::expectFindReferences(
      world.services, {.text = "B infers <|<|>T|>: 'b';\nC infers <|T|>: 'c';\n"
                               "D: x=[<|<|>T|>];",
                       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "B infers <|T|>: 'b';\nC infers <|T|>: 'c';\n"
                            "D: x=[<|<|>T|>];",
                    .newName = "U"});
}

void a_rule_renames_its_calls_and_type_names() {
  const World world;
  ct::expectRename(world.services, {.text = "entry <|A|>: x=[<|A|>] <|<|>A|>;",
                                    .newName = "Z"});
}

void imports_are_followed() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///w/c.langium", "C: 'c';\ninterface I {}"},
       {"file:///w/sub/b.langium", "import '../c.langium'\nB: 'b';"},
       {"file:///w/other.langium", "Other: 'o';"},
       {"file:///w/a.langium", "import './sub/b'\nentry A: B C x=[I] Other;"}},
      cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///w/a.langium").document,
                  {.message = unresolved("AbstractRule", "Other")});
  CHECK(files.at("file:///w/a.langium").document->diagnostics.size() == 1);
  const auto* const root =
      files.at("file:///w/a.langium")
          .document->parseResult.valueAs<langium::ast::Grammar>();
  const auto* const rule =
      cursiv::ast_cast<langium::ast::ParserRule>(root->rules[0]);
  const auto* const group =
      cursiv::ast_cast<langium::ast::Group>(rule->definition);
  const auto* const call =
      cursiv::ast_cast<langium::ast::RuleCall>(group->elements[1]);
  CHECK(call->rule->getDocument()->uri == "file:///w/c.langium");

  // The names of an import leave with it.
  files.parse({{"file:///w/sub/b.langium", "B: 'b';"}}, cursiv::kNoCancel,
              {.validation = true});
  CHECK(files.at("file:///w/a.langium").document->diagnostics.size() == 3);
}

// What an importer sees follows its own imports and those of the others, also
// in a circle.
void the_links_follow_the_import_lines() {
  const World world;
  ct::TestWorkspace files(world.shared);
  const auto errors = [&](std::string_view uri) {
    return files.at(uri).document->diagnostics.size();
  };
  const auto change = [&](std::string uri, std::string text) {
    files.parse({{std::move(uri), std::move(text)}}, cursiv::kNoCancel,
                {.validation = true});
  };
  files.parse({{"file:///i/c.langium", "B infers T: 'c';\nimport './a'"},
               {"file:///i/b.langium", "import './c'"},
               {"file:///i/a.langium", "import './b'\nentry A: B x=[T];"}},
              cursiv::kNoCancel, {.validation = true});
  change("file:///i/c.langium", "import './a'\nB infers T: 'c';");
  CHECK(errors("file:///i/a.langium") == 0);
  // The file in between drops its import: `B` and `T` are gone.
  change("file:///i/b.langium", "Unused: 'u';");
  CHECK(errors("file:///i/a.langium") == 2);
  change("file:///i/a.langium", "import './c'\nentry A: B x=[T];");
  CHECK(errors("file:///i/a.langium") == 0);
}

// A file that is not in the workspace could declare any name.
void a_missing_import_hides_unknown_names() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///m/a.langium", "import './b'\nentry A: B;"}},
              cursiv::kNoCancel, {.validation = true});
  CHECK(files.at("file:///m/a.langium").document->diagnostics.empty());
  // A grammar that is no file has nowhere to import from.
  files.parse({{"untitled:a.langium", "import './b'\nentry A: B;"}},
              cursiv::kNoCancel, {.validation = true});
  CHECK(files.at("untitled:a.langium").document->diagnostics.empty());
  // An empty path imports nothing.
  CHECK(messages(world, "import ''\nentry A: B;") ==
        std::vector{unresolved("AbstractRule", "B")});
}

void completion_offers_the_names_in_reach() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///k/lib.langium", "Imported: 'i';"},
               {"file:///k/other.langium", "Elsewhere: 'e';"}},
              cursiv::kNoCancel);
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "import './lib'\nentry A: <|>;\nLocal: 'l';",
          .assertion =
              [](const cursiv::lsp::CompletionList& list) {
                CHECK(ct::offers(list, "Local"));
                CHECK(ct::offers(list, "Imported"));
                CHECK(!ct::offers(list, "Elsewhere"));
              },
          .parseOptions = {.documentUri = "file:///k/a.langium"}});
  // A type still being typed has no name to offer.
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "A: x=[<|>B];\nB infers : 'b';",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(!ct::offers(list, ""));
          }});
}

void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR))
    CHECK(messages(world, ct::readFile(entry.path().string())).empty());
}

}  // namespace

int main() {
  ct::countExpectations();
  every_call_and_type_name_links();
  a_name_links_to_its_own_kind();
  an_inferred_type_has_several_declarations();
  a_rule_renames_its_calls_and_type_names();
  imports_are_followed();
  the_links_follow_the_import_lines();
  a_missing_import_hides_unknown_names();
  completion_offers_the_names_in_reach();
  the_examples_link();
  return ct::report("langium_references_test");
}
