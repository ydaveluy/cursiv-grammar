// How symbols link: to the declarations of the same grammar first, then to the
// predefined tokens, and what the editor makes of those links.

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "bison/LspModule.hpp"
#include "bison/ast.hpp"
#include "bison/workspace/BisonWorkspaceManager.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/ExpectedWorkspaceSymbols.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/navigation/RenameProvider.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/Documents.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<bison::BisonServices, bison::BisonSharedServices>
      language = cursiv::createLspLanguage<
          bison::BisonServices, bison::BisonSharedServices,
          bison::install_core_module, bison::install_lsp_module>();
  const bison::BisonServices& services = language.language;
  const bison::BisonSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

void every_use_links_to_the_declaration() {
  const World world;
  for (const auto* const text : {
           // A rule comes before its `%nterm`, a `%token` before its `%left`.
           "%nterm <x> e\n%%\ns: 'a' <|>e;\n<|e|>: 'b';\n",
           "%left PLUS\n%token <|PLUS|>\n%%\ns: PL<|>US;\n",
           "%%\ns: A<|>;\n%token <|A|>;\n",
           "%left A\n%term <|A|>\n%%\ns: <|>A;\n",
           "%left <|NEG|>\n%%\ns: 'a' %prec <|>NEG;\n",
           "%left <|'+'|>\n%%\ns: 'a' '<|>+' 'b';\n",
           "%start <|>s\n%%\n<|s|>: 'a';\n",
           "%type <x> <|>s\n%%\n<|s|>: 'a';\n",
           "%token <|A|>\n%destructor { } <*> <|>A\n%%\ns: A;\n",
           "%token <|A|>\n%printer { } <|>A\n%%\ns: A;\n",
           // A string stands for the token that has it as an alias.
           "%token <|EQ|> 1 \"==\"\n%%\ns: 'a' \"<|>==\";\n",
           "%left \"<|>==\"\n%token <|EQ|> _(\"==\")\n%%\ns: 'a';\n",
           "%%\ns: 'a' %prec \"<|>==\";\n%token <|EQ|> \"==\";\n",
       })
    ct::expectGoToDefinition(world.services, {.text = text});
}

void references_and_rename_reach_every_place() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = "%left <|<|>EQ|>\n%token <|EQ|> \"==\"\n%type <x> <|EQ|>\n"
               "%%\ns: <|E<|>Q|> <|\"==\"|> %prec <|EQ|>;\n",
       .includeDeclaration = true});
  ct::expectFindReferences(world.services,
                           {.text = "%left EQ\n%token E<|>Q \"==\"\n%%\n"
                                    "s: <|EQ|> <|\"==\"|>;\n"});
  // The strings keep their text.
  ct::expectRename(world.services,
                   {.text = "%left <|EQ|> \"==\"\n%token <|EQ|> \"==\"\n%%\n"
                            "s: 'a' <|E<|>Q|>[EQ] \"==\" { $EQ; };\n",
                    .newName = "EQUAL"});
  ct::expectRename(world.services,
                   {.text = "%nterm <|e|>\n%start <|e|>\n%%\n<|<|>e|>: 'a';\n"
                            "s: <|e|>;\n<|e|>: 'b';\n",
                    .newName = "exp"});
}

void unknown_symbols_are_reported_as_bison_does() {
  const World world;
  constexpr auto error = cursiv::DiagnosticSeverity::Error;
  constexpr auto warning = cursiv::DiagnosticSeverity::Warning;
  const auto check = [&](std::string text,
                         cursiv::DiagnosticSeverity severity) {
    const auto offset = static_cast<cursiv::TextOffset>(text.find("zz"));
    const auto result = ct::validationHelper(world.services, std::move(text));
    CHECK(result.diagnostics.size() == 1);
    ct::expectIssue(result,
                    {.severity = severity, .offset = offset, .length = 2});
  };
  check("%%\ns: zz;", error);
  check("%start zz\n%%\ns: 'a';", error);
  check("%token T\n%start s zz\n%%\ns: T;", error);
  check("%type <x> zz\n%%\ns: 'a';", warning);
  check("%destructor { } zz\n%%\ns: 'a';", warning);
  check("%printer { } zz\n%%\ns: 'a';", warning);
  check("%%\ns: 'a' %prec zz;", warning);

  // `%prec` makes a token of the name.
  const auto result =
      ct::validationHelper(world.services, "%%\ns: ZZ | 'a' %prec ZZ;");
  CHECK(result.diagnostics.size() == 2);
  ct::expectNoIssues(result, {.severity = error});
  // `%start` takes a rule, `%prec` a token.
  ct::expectError(
      ct::validationHelper(world.services, "%token T\n%start T\n%%\ns: T;"),
      "Could not resolve reference to Production named 'T'.");
  ct::expectWarning(
      ct::validationHelper(world.services, "%%\ns: 'a' %prec t;\nt: 'b';"),
      "Could not resolve reference to TokenSymbol named 't'.");
}

void a_literal_needs_no_declaration() {
  const World world;
  ct::expectNoIssues(ct::validationHelper(
      world.services,
      "%left \"a\"\n%type <x> \"b\"\n%%\ns: 'a' \"c\" %prec \"d\";"));
  ct::expectError(
      ct::validationHelper(world.services, "%type <x> 'ab'\n%%\ns: 'a';"),
      "a character literal must contain one byte", {.offset = 10, .length = 4});
}

void the_predefined_tokens_are_known() {
  const World world;
  const auto document = ct::parseHelper(
      world.services, "%%\ns: error | YYEOF | YYUNDEF | YYerror;");
  int linked = 0;
  for (const auto* const node : document->parseResult.nodes())
    if (const auto* const use = cursiv::ast_cast<bison::ast::SymbolRef>(node)) {
      REQUIRE(use->symbol);
      CHECK(use->symbol.target()->getDocument()->uri == bison::kLibraryUri);
      ++linked;
    }
  CHECK(linked == 4);
  // Their document is read-only.
  CHECK(!world.services.renameProvider->prepareRename(
      *document, {.line = 1, .character = 3}, cursiv::kNoCancel));

  // A grammar may declare one again: its own comes first.
  ct::expectGoToDefinition(
      world.services,
      {.text = "%token <|YYEOF|> 0 \"end\"\n%%\ns: 'a' <|>YYEOF;\n"});

  const auto library = world.shared.documents->getDocument(bison::kLibraryUri);
  REQUIRE(library);
  CHECK(library->diagnostics.empty());
}

void a_grammar_ignores_the_symbols_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.y", "%token NUM\n%%\nexp: NUM;"},
               {"file:///two.y", "%%\ns: NUM exp;"}},
              cursiv::kNoCancel, {.validation = true});
  const auto& other = *files.at("file:///two.y").document;
  ct::expectIssue(other, {.offset = 6, .length = 3});
  ct::expectIssue(other, {.offset = 10, .length = 3});
}

void the_workspace_lists_the_rules_and_the_named_tokens() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.y", "%token NUM '+'\n%%\nexp: NUM;"}},
              cursiv::kNoCancel);
  ct::expectWorkspaceSymbols(
      world.shared, ct::ExpectedWorkspaceSymbolsList{
                        .expectedSymbols = {"NUM", "exp", "error", "YYEOF",
                                            "YYUNDEF", "YYerror"},
                        .match = ct::SymbolMatch::ExactSet});
}

void completion_offers_the_symbols_in_scope_once() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///other.y", "%token ELSEWHERE\n%%\nother: 'a';"}},
              cursiv::kNoCancel);
  const auto offers = [&](std::string text, std::vector<std::string> names) {
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text = std::move(text),
            .assertion = [&](const cursiv::lsp::CompletionList& list) {
              std::vector<std::string> found;
              for (const auto& item : list.items)
                if (item.detail != "Keyword") found.push_back(item.label);
              CHECK(found == names);
            }});
  };
  offers(
      "%nterm <x> exp\n%token NUM EQ \"==\"\n%left NUM\n%%\nexp: <|>;",
      {"exp", "NUM", "EQ", "\"==\"", "error", "YYEOF", "YYUNDEF", "YYerror"});
  // `%prec` takes a token, `%start` a rule.
  offers("%nterm <x> exp\n%token NUM\n%%\nexp: 'a' %prec <|>;",
         {"NUM", "error", "YYEOF", "YYUNDEF", "YYerror"});
  offers("%token NUM\n%start <|>\n%%\nexp: NUM;", {"exp"});
}

void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR))
    ct::expectNoIssues(ct::validationHelper(
        world.services, ct::readFile(entry.path().string())));
}

}  // namespace

int main() {
  ct::countExpectations();
  every_use_links_to_the_declaration();
  references_and_rename_reach_every_place();
  unknown_symbols_are_reported_as_bison_does();
  a_literal_needs_no_declaration();
  the_predefined_tokens_are_known();
  a_grammar_ignores_the_symbols_of_other_files();
  the_workspace_lists_the_rules_and_the_named_tokens();
  completion_offers_the_symbols_in_scope_once();
  the_examples_link();
  return ct::report("bison_references_test");
}
