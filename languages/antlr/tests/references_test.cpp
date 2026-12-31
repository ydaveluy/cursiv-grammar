// How the names of a grammar link, alone and through `import` and `tokenVocab`,
// and what the editor makes of those links.

#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "antlr/LspModule.hpp"
#include "antlr/ast.hpp"
#include "antlr/workspace/AntlrWorkspaceManager.hpp"
#include "cursiv/AstAssertions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/navigation/RenameProvider.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/DocumentBuilder.hpp"
#include "cursiv/workspace/Documents.hpp"

namespace {

namespace ast = antlr::ast;
namespace ct = cursiv::test;
namespace fs = std::filesystem;
using cursiv::kNoCancel;
using Severity = cursiv::DiagnosticSeverity;

struct World {
  cursiv::CoreLanguage<antlr::AntlrServices, antlr::AntlrSharedServices>
      language = cursiv::createLspLanguage<
          antlr::AntlrServices, antlr::AntlrSharedServices,
          antlr::install_core_module, antlr::install_lsp_module>();
  const antlr::AntlrServices& services = language.language;
  const antlr::AntlrSharedServices& shared = *language.shared;

  World() { shared.workspaceManager->initializeWorkspace({}, kNoCancel); }
};

std::string unresolved(std::string_view type, std::string_view name) {
  return "Could not resolve reference to " + std::string(type) + " named '" +
         std::string(name) + "'.";
}

// Checks that `document` has this diagnostic only, or none.
void expect_only(const cursiv::Document& document,
                 std::optional<Severity> severity, std::string message = {}) {
  CHECK(document.diagnostics.size() == (severity ? 1 : 0));
  if (severity)
    ct::expectIssue(document,
                    {.message = std::move(message), .severity = severity});
}

void a_name_links_to_its_declaration() {
  const World world;
  for (const auto* const text : {
           "grammar T; r: x=<|>s; <|s|>: 'a';",
           "grammar T; r: <|>ID; <|ID|>: 'a';",
           "grammar T; tokens { <|ID|> } r: ~(<|>ID | 'a');",
           "lexer grammar T; A: <|>B; fragment <|B|>: 'b';",
           "lexer grammar T; A: <|>B; mode M; <|B|>: 'b';",
           "lexer grammar T; A: 'a' -> type(<|>B); mode M; <|B|>: 'b';",
           "lexer grammar T; tokens { <|B|> } A: 'a' -> type(<|>B);",
           "lexer grammar T; tokens { B } A: 'a' -> type(<|>B); <|B|>: 'b';",
           "lexer grammar T; tokens { <|B|> } A: 'a' -> type(<|>B);"
           "fragment B: 'b';",
           "lexer grammar T; A: 'a' -> mode(<|>M); mode <|M|>; M: 'b';",
           "lexer grammar T; A: 'a' -> pushMode(<|>M); mode <|M|>; B: 'b';",
           "lexer grammar T; channels { <|C|> } A: 'a' -> channel(<|>C);",
       })
    ct::expectGoToDefinition(world.services, {.text = text});

  ct::expectFindReferences(
      world.services,
      {.text = "grammar T; r: <|<|>ID|> (s | xs+=<|ID|>+); s: ~<|ID|>;"
               "<|ID|>: 'a'; B: 'b' -> type(<|ID|>);",
       .includeDeclaration = true});
  ct::expectRename(
      world.services,
      {.text = "grammar T; <|expr|>: <|e<|>xpr|> '+' <|expr|> # Add"
               " | expr=ID # Id; ID: 'a';",
       .newName = "value"});
  ct::expectRename(world.services,
                   {.text = "grammar T; tokens { ID } r: <|I<|>D|>;"
                            "<|ID|>: 'a';",
                    .newName = "NAME"});
}

void an_unknown_name_is_reported_as_antlr_does() {
  const World world;
  const struct {
    std::string text;
    std::optional<Severity> severity = {};
    std::string message = {};
  } cases[] = {
      {"grammar T; r: s;", Severity::Error, unresolved("ParserRule", "s")},
      // The parser defines its unknown tokens, a lexer rule does not.
      {"grammar T; r: ID;", Severity::Warning, unresolved("Token", "ID")},
      {"lexer grammar T; A: ID;", Severity::Error, unresolved("Token", "ID")},
      {"grammar T; r: 'a'; A: ID;", Severity::Error, unresolved("Token", "ID")},
      // A fragment is no token, and a token without a rule cannot be called.
      {"grammar T; r: F; fragment F: 'f';", Severity::Warning,
       unresolved("Token", "F")},
      {"lexer grammar T; A: 'a' -> type(F); fragment F: 'f';", Severity::Error,
       unresolved("Token", "F")},
      {"lexer grammar T; tokens { ID } A: ID;", Severity::Error,
       unresolved("Token", "ID")},
      {"grammar T; r: 'a'; A: r;", Severity::Error,
       "A lexer rule cannot reference a parser rule"},
      // Each command takes one kind of name, or a number.
      {"lexer grammar T; A: 'a' -> type(M); mode M; B: 'b';", Severity::Error,
       unresolved("Token", "M")},
      {"lexer grammar T; A: 'a' -> mode(A);", Severity::Error,
       unresolved("Mode", "A")},
      {"lexer grammar T; A: 'a' -> pushMode(HIDDEN);", Severity::Error,
       unresolved("Mode", "HIDDEN")},
      {"lexer grammar T; A: 'a' -> channel(A);", Severity::Error,
       unresolved("Channel", "A")},
      {"lexer grammar T; A: 'a' -> type(1), channel(2), pushMode(0), "
       "other(X);"},
  };
  for (const auto& [text, severity, message] : cases)
    expect_only(*ct::validationHelper(world.services, text).document, severity,
                message);
}

void the_built_in_names_are_known() {
  const World world;
  const auto result = ct::validationHelper(
      world.services,
      "lexer grammar T; A: 'a' EOF -> channel(HIDDEN), mode(DEFAULT_MODE);"
      "B: 'b' -> type(EOF), channel(DEFAULT_TOKEN_CHANNEL);");
  CHECK(result.diagnostics.empty());
  REQUIRE(!result.document->hasLinkingErrors());
  for (const auto* const command :
       ct::nodes<ast::LexerCommand>(*result.document))
    CHECK(command->target.target()->getDocument()->uri == antlr::kLibraryUri);
  CHECK(ct::validationHelper(world.services, "grammar T; r: 'a' EOF;")
            .diagnostics.empty());

  const auto library = world.shared.documents->getDocument(antlr::kLibraryUri);
  REQUIRE(library);
  CHECK(library->diagnostics.empty());
}

// The own names win, then those of the first import, with what it imports.
void a_grammar_sees_the_grammars_it_imports() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///a/T.g4",
        "grammar T; import <|import>Z, x=B; r: <|own>own <|first>both "
        "<|deep>deep other; <|own:own|>: 'o'; A: F;"},
       {"file:///a/Z.g4",
        "grammar <|import:Z|>; import C; own: 'x'; <|first:both|>: 'a';"},
       {"file:///a/C.g4",
        "grammar C; import Z; <|deep:deep|>: 'c'; fragment F: 'f';"},
       {"file:///a/B.g4", "parser grammar B; both: 'b'; deep: 'b';"},
       {"file:///b/B.g4", "grammar B; other: 'o';"},
       {"file:///b/U.g4", "grammar U; import B; r: other;"}},
      kNoCancel, {.validation = true});
  for (const auto* const name : {"import", "own", "first", "deep"})
    files.expectDefinition("file:///a/T.g4", name, kNoCancel);
  expect_only(*files.at("file:///a/T.g4").document, Severity::Error,
              unresolved("ParserRule", "other"));
  expect_only(*files.at("file:///b/U.g4").document, {});
}

// ANTLR checks the names once all the imported rules are in one grammar.
void an_imported_grammar_may_use_the_names_of_its_importer() {
  const World world;
  ct::TestWorkspace files(world.shared);
  const cursiv::BuildOptions validate{.validation = true};
  files.parse(
      {{"file:///T.g4", "grammar T; import Part; s: r; ID: 'i';"},
       {"file:///Part.g4", "parser grammar Part; r: s;"},
       {"file:///P.g4", "parser grammar P; options { tokenVocab = L; } r: A;"},
       {"file:///L.g4", "lexer grammar L; A: B;"}},
      kNoCancel, validate);
  const auto& part = *files.at("file:///Part.g4").document;
  expect_only(part, {});
  // `tokenVocab` only reads the tokens of a finished grammar.
  expect_only(*files.at("file:///L.g4").document, Severity::Error,
              unresolved("Token", "B"));
  files.parse({{"file:///T.g4", "grammar T; s: 'a';"}}, kNoCancel, validate);
  expect_only(part, Severity::Error, unresolved("ParserRule", "s"));
}

void a_grammar_is_found_by_the_name_of_its_file() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///P.g4",
        "parser grammar P; options { tokenVocab = <|vocab>L; }"
        "r: <|token>ID;"},
       {"file:///L-old.g4", "lexer grammar L; ID: 'o';"},
       {"file:///L.g4", "lexer grammar <|vocab:L|>; <|token:ID|>: 'i';"}},
      kNoCancel);
  for (const auto* const name : {"vocab", "token"})
    files.expectDefinition("file:///P.g4", name, kNoCancel);
}

void a_lexer_imports_modes_and_channels() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///T.g4",
                "lexer grammar T; import L;"
                "A: <|token>B -> mode(<|mode>M), channel(<|channel>C);"},
               {"file:///L.g4",
                "lexer grammar L; channels { <|channel:C|> }"
                "mode <|mode:M|>; <|token:B|>: 'b';"}},
              kNoCancel);
  for (const auto* const name : {"token", "mode", "channel"})
    files.expectDefinition("file:///T.g4", name, kNoCancel);
}

void token_vocab_brings_in_tokens_only() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///P.g4",
        "parser grammar P; options { tokenVocab = <|vocab>L; }"
        "r: <|token>ID <|deep>NUMBER s;"},
       {"file:///L.g4",
        "grammar <|vocab:L|>; options { tokenVocab = N; } s: ID;"
        "<|token:ID|>: 'i' -> type(NUMBER);"},
       {"file:///N.g4", "lexer grammar N; <|deep:NUMBER|>: [0-9];"},
       {"file:///Both.g4",
        "parser grammar Both; import L; options { tokenVocab = L; } r: "
        "NUMBER;"},
       {"file:///X.g4", "lexer grammar X; options { tokenVocab = L; } A: ID;"},
       {"file:///Main.g4", "parser grammar Main; import Part; r: ID;"},
       {"file:///Part.g4",
        "parser grammar Part; options { tokenVocab = L; } s: ID;"}},
      kNoCancel, {.validation = true});
  for (const auto* const name : {"vocab", "token", "deep"})
    files.expectDefinition("file:///P.g4", name, kNoCancel);
  expect_only(*files.at("file:///P.g4").document, Severity::Error,
              unresolved("ParserRule", "s"));
  expect_only(*files.at("file:///Both.g4").document, {});
  // A lexer rule only calls the rules of its own grammar.
  expect_only(*files.at("file:///X.g4").document, Severity::Error,
              unresolved("Token", "ID"));
  // The `tokenVocab` of an imported grammar stays its own.
  expect_only(*files.at("file:///Main.g4").document, Severity::Warning,
              unresolved("Token", "ID"));
  for (const auto* const uri : {"file:///L.g4", "file:///Part.g4"})
    CHECK(!files.at(uri).document->hasLinkingErrors());

  files.rename("file:///P.g4", "token", "NAME", kNoCancel);
  CHECK(files.at("file:///P.g4").document->textDocument().getText() ==
        "parser grammar P; options { tokenVocab = L; }"
        "r: NAME NUMBER s;");
  CHECK(files.at("file:///L.g4").document->textDocument().getText() ==
        "grammar L; options { tokenVocab = N; } s: NAME;"
        "NAME: 'i' -> type(NUMBER);");
}

void a_grammar_keeps_the_name_of_its_file() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///P.g4",
                "parser grammar P; options { tokenVocab = <|use>L; } r: ID;"},
               {"file:///L.g4", "grammar <|name>L; s: ID; ID: 'i';"}},
              kNoCancel);
  const auto& provider = *world.services.renameProvider;
  for (const auto& [uri, label] :
       {std::pair{"file:///P.g4", "use"}, std::pair{"file:///L.g4", "name"}}) {
    const auto& document = *files.at(uri).document;
    const auto position = files.at(uri).lspRange(label).start;
    CHECK(!provider.prepareRename(document, position, kNoCancel));
    CHECK(!provider.rename(document, position, "Words", kNoCancel));
  }
}

// A grammar that is not in the workspace may declare any name.
void a_missing_grammar_silences_what_it_could_declare() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///Import.g4",
        "lexer grammar Import; import Missing;"
        "A: B -> type(C), channel(D), mode(E);"},
       {"file:///Deep.g4", "grammar Deep; import Middle; r: s ID;"},
       {"file:///Middle.g4", "grammar Middle; import Missing; m: 'm';"},
       {"file:///Vocab.g4",
        "lexer grammar Vocab; options { tokenVocab = Missing; }"
        "A: 'a' -> type(X);"},
       {"file:///Quoted.g4",
        "parser grammar Quoted; options { tokenVocab = '../Q'; } r: ID;"},
       {"file:///Rule.g4",
        "parser grammar Rule; options { tokenVocab = Vocab; } r: ID s;"}},
      kNoCancel, {.validation = true});
  for (const auto* const uri : {"file:///Import.g4", "file:///Deep.g4",
                                "file:///Vocab.g4", "file:///Quoted.g4"})
    expect_only(*files.at(uri).document, {});
  expect_only(*files.at("file:///Rule.g4").document, Severity::Error,
              unresolved("ParserRule", "s"));
}

void a_change_behind_an_import_is_followed() {
  const World world;
  ct::TestWorkspace files(world.shared);
  const cursiv::BuildOptions validate{.validation = true};
  const ct::TestFile middle{"file:///B.g4", "grammar B; import C; b: 'b';"};
  files.parse({{"file:///T.g4", "grammar T; import A; r: c;"},
               {"file:///A.g4", "grammar A; import B; a: 'a';"},
               middle,
               {"file:///C.g4", "grammar C; c: 'c';"}},
              kNoCancel, validate);
  const auto& grammar = *files.at("file:///T.g4").document;
  expect_only(grammar, {});
  files.parse({{"file:///B.g4", "grammar B; b: 'b';"}}, kNoCancel, validate);
  expect_only(grammar, Severity::Error, unresolved("ParserRule", "c"));
  files.parse({middle}, kNoCancel, validate);
  expect_only(grammar, {});
}

void an_edit_relinks_only_the_grammars_that_use_the_file() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///P.g4", "parser grammar P; options { tokenVocab = L; } r: ID;"},
       {"file:///L.g4", "lexer grammar L; ID: 'i';"},
       {"file:///Other.g4", "lexer grammar Other; ID: 'i';"}},
      kNoCancel);
  bool relinked = false;
  const auto subscription = world.shared.documentBuilder->onReset(
      [&](const cursiv::Document& document, cursiv::DocumentState) {
        relinked |= document.uri == "file:///P.g4";
      });
  files.parse({{"file:///Other.g4", "lexer grammar Other; ID: 'o';"}},
              kNoCancel);
  CHECK(!relinked);
  files.parse({{"file:///L.g4", "lexer grammar L; ID: 'l';"}}, kNoCancel);
  CHECK(relinked);
}

void completion_offers_the_names_in_scope() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///Other.g4", "grammar Other; elsewhere: 'a';"}},
              kNoCancel);
  const std::vector<std::string> names{
      "s",         "ID",           "F",     "EOF",  "M",       "C", "HIDDEN",
      "elsewhere", "DEFAULT_MODE", "Other", "skip", "pushMode"};
  const std::map<std::string, std::vector<std::string>> cases{
      {"grammar T; r: <|> ; s: 'a'; ID: F; fragment F: 'f';",
       {"s", "ID", "EOF"}},
      {"grammar T; s: 'a'; ID: F | <|> ; fragment F: 'f';", {"ID", "F", "EOF"}},
      {"lexer grammar T; ID: 'a' -> <|> ;", {"skip", "pushMode"}},
      {"lexer grammar T; ID: 'a' -> mode(<|>); mode M; F: 'f';",
       {"M", "DEFAULT_MODE"}},
      {"lexer grammar T; channels { C } ID: 'a' -> channel(<|>);",
       {"C", "HIDDEN"}},
  };
  for (const auto& [text, offered] : cases)
    ct::expectCompletion(
        world.services,
        ct::ExpectedCompletionCallback{
            .text = text,
            .assertion = [&](const cursiv::lsp::CompletionList& list) {
              std::vector<std::string> found;
              for (const auto& name : names)
                if (ct::offers(list, name)) found.push_back(name);
              CHECK(found == offered);
            }});
}

// Two examples import a grammar that is not there, and two hold no rule.
void the_examples_link() {
  const World world;
  std::vector<std::string> uris, texts;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    uris.push_back("file:///" + entry.path().filename().string());
    texts.push_back(ct::readFile(entry.path().string()));
  }
  std::vector<ct::TestFile> inputs;
  for (std::size_t i = 0; i < uris.size(); ++i)
    inputs.push_back({uris[i], texts[i]});

  ct::TestWorkspace files(world.shared);
  for (const auto& document :
       files.parse(inputs, kNoCancel, {.validation = true})) {
    const auto name = fs::path(document->uri).filename();
    CHECK(document->hasLinkingErrors() ==
          (name == "LexBasic.g4" || name == "TrapC.g4"));
    if (name == "three.g4" || name == "twocomments.g4")
      expect_only(*document, Severity::Error,
                  "A grammar requires at least one rule");
    else
      expect_only(*document, {});
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_its_declaration();
  an_unknown_name_is_reported_as_antlr_does();
  the_built_in_names_are_known();
  a_grammar_sees_the_grammars_it_imports();
  an_imported_grammar_may_use_the_names_of_its_importer();
  a_grammar_is_found_by_the_name_of_its_file();
  a_lexer_imports_modes_and_channels();
  token_vocab_brings_in_tokens_only();
  a_grammar_keeps_the_name_of_its_file();
  a_missing_grammar_silences_what_it_could_declare();
  a_change_behind_an_import_is_followed();
  an_edit_relinks_only_the_grammars_that_use_the_file();
  completion_offers_the_names_in_scope();
  the_examples_link();
  return ct::report("antlr_references_test");
}
