// How the names of types and classes link, in a module and through `IMPORTS`,
// and what the editor makes of those links.

#include <algorithm>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "asn/LspModule.hpp"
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
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/Document.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;
using cursiv::kNoCancel;

const auto language =
    cursiv::createLspLanguage<asn::AsnServices, asn::AsnSharedServices,
                              asn::install_core_module,
                              asn::install_lsp_module>();
const asn::AsnServices& services = language.language;

constexpr std::string_view kMain = "file:///asn/main.asn";
constexpr std::string_view kLib = "file:///asn/lib.asn";

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Decl or Parameter named '" +
         std::string(name) + "'.";
}

std::string unknownSymbol(std::string_view name) {
  return "Could not resolve reference to Decl named '" + std::string(name) +
         "'.";
}

std::string module(std::string_view name, std::string_view body) {
  return std::string(name) + " DEFINITIONS ::= BEGIN\n" + std::string(body) +
         "\nEND\n";
}

// Builds and validates `files` in one workspace.
struct World : ct::TestWorkspace {
  World() : TestWorkspace(*language.shared) {}
  void write(std::initializer_list<ct::TestFile> files) {
    parse(files, kNoCancel, {.validation = true});
  }
  const cursiv::Document& main() const { return *at(kMain).document; }
};

void a_name_links_to_its_declaration() {
  for (const std::string text : {
           // A type may be used before its declaration, at any depth.
           "A ::= SEQUENCE { a SEQUENCE OF <|>T }\n<|T|> ::= INTEGER",
           // A parameterized type, and its parameters inside it.
           "<|List|> {E} ::= SEQUENCE OF E\nA ::= <|>List {INTEGER}",
           "List {<|E|>} ::= SEQUENCE OF <|>E",
           // A class, as a governor and before `.&`.
           "<|C|> ::= CLASS { &id INTEGER }\nA ::= <|>C.&id",
           "<|C|> ::= CLASS { &id INTEGER }\no <|>C ::= { a }",
           // A value given as an actual parameter.
           "<|max|> INTEGER ::= 2\nL {INTEGER : n} ::= INTEGER (0..n)\n"
           "A ::= L {<|>max}",
           // A value set used as a type.
           "<|Set|> INTEGER ::= {5}\nA ::= <|>Set",
           // A qualified name of the same module.
           "<|T|> ::= NULL\nA ::= M.<|>T",
           "EXPORTS <|>T;\n<|T|> ::= NULL",
       })
    ct::expectGoToDefinition(services, {.text = module("M", text)});
  ct::expectFindReferences(
      services, {.text = module("M",
                                "EXPORTS <|T|>;\n<|<|>T|> ::= INTEGER\n"
                                "A ::= SEQUENCE { a <|T|>, b M.<|T|> }"),
                 .includeDeclaration = true});
}

void an_unknown_name_is_an_error() {
  const auto result = ct::validationHelper(
      services, module("M",
                       "EXPORTS None;\nA ::= SEQUENCE { a Missing, b C.&id }\n"
                       "B ::= b\nP {E} ::= E\nF ::= E\nG ::= P {Nope}"));
  ct::expectError(result, unknownSymbol("None"));
  ct::expectError(result, unresolved("Missing"));
  ct::expectError(result, unresolved("C"));
  ct::expectError(result, unresolved("b"));
  // A parameter ends with its assignment.
  ct::expectError(result, unresolved("E"));
  ct::expectError(result, unresolved("Nope"));
  CHECK(result.diagnostics.size() == 6);
}

void a_built_in_type_and_a_value_are_quiet() {
  const auto result = ct::validationHelper(
      services,
      module("M",
             "A ::= SEQUENCE { a UTF8String, b GeneralizedTime, c ANY,\n"
             "  g RELATIVE-OID-IRI,\n"
             "  d TYPE-IDENTIFIER.&id, e PrintableString, f IA5String }\n"
             "L {T} ::= T\nB ::= L {red}"));
  CHECK(result.diagnostics.empty());
}

void a_module_sees_the_names_it_imports() {
  World files;
  files.write(
      {{kMain,
        module("Main",
               "IMPORTS <|type>Type, <|param>List{}, <|class>KLASS\n"
               "  FROM Lib;\n"
               "A ::= SEQUENCE { a <|use>Type, b <|list>List {<|own>Own},\n"
               "  c <|klass>KLASS.&id, d Lib.<|qualified>Other }\n"
               "Own ::= NULL")},
       {kLib, module("Lib",
                     "<|type:Type|><|use:|> ::= INTEGER\n"
                     "<|param:List|><|list:|> {E} ::= SEQUENCE OF E\n"
                     "<|class:KLASS|><|klass:|> ::= CLASS { &id INTEGER }\n"
                     "<|qualified:Other|> ::= NULL")}});
  ct::expectNoIssues(files.main());
  for (const auto* const label : {"type", "param", "class", "qualified"})
    files.expectDefinition(kMain, label, kNoCancel);
}

void a_module_sees_no_other_name() {
  World files;
  files.write({{kMain, module("Main",
                              "IMPORTS Type, Nothing FROM Lib;\n"
                              "A ::= SEQUENCE { a Type, b Hidden, c Lib.None,\n"
                              "  d Nothing }\n"
                              "B ::= Lib.Hidden\nLocal ::= NULL\n"
                              "C ::= Lib.Local\nD ::= Other.Type")},
               {kLib, module("Lib", "Type ::= NULL\nHidden ::= NULL")},
               {"file:///asn/other.asn", module("Other", "Foo ::= NULL")}});
  // An imported name is reported on its `IMPORTS` line only.
  ct::expectIssue(files.main(), {.message = unknownSymbol("Nothing")});
  ct::expectIssue(files.main(), {.message = unresolved("Hidden")});
  ct::expectIssue(files.main(), {.message = unresolved("None")});
  ct::expectIssue(files.main(), {.message = unresolved("Local")});
  // `Other.Type`: the import of `Type` from `Lib` does not excuse it.
  ct::expectIssue(files.main(), {.message = unresolved("Type")});
  CHECK(files.main().diagnostics.size() == 5);
}

// The names of a module that nobody has loaded are not reported.
void a_missing_module_is_not_reported() {
  World files;
  files.write({{kMain, module("Main",
                              "IMPORTS Type FROM Lib;\n"
                              "A ::= SEQUENCE { a Type, b Lib.Other }\n"
                              "B ::= Typo")}});
  ct::expectIssue(files.main(), {.message = unresolved("Typo")});
  CHECK(files.main().diagnostics.size() == 1);

  files.write({{kLib, module("Lib", "Type ::= NULL")}});
  ct::expectIssue(files.main(), {.message = unresolved("Other")});
  CHECK(files.main().diagnostics.size() == 2);
}

void a_module_hands_on_the_names_it_imports() {
  World files;
  files.write(
      {{kMain, module("Main",
                      "IMPORTS <|a>Type, Gone FROM Mid;\n"
                      "A ::= SEQUENCE { a <|b>Type, b Mid.<|c>Type, c Gone }")},
       {"file:///asn/mid.asn",
        module("Mid", "IMPORTS Type FROM Lib Gone FROM Far;")},
       {kLib, module("Lib", "<|a:<|b:<|c:Type|>|>|> ::= NULL")}});
  ct::expectNoIssues(files.main());
  for (const auto* const label : {"a", "b", "c"})
    files.expectDefinition(kMain, label, kNoCancel);
  // Two modules that import a name from each other end the search.
  files.write(
      {{kMain, module("Main", "IMPORTS T FROM Loop;\nA ::= T")},
       {"file:///asn/loop.asn", module("Loop", "IMPORTS T FROM Main;")}});
  ct::expectNoIssues(files.main());
}

void a_rename_reaches_the_modules_that_import() {
  World files;
  files.write(
      {{kMain, module("Main",
                      "IMPORTS <|a>Type FROM Lib;\n"
                      "A ::= SEQUENCE { a Type, b Lib.Type }")},
       {kLib, module("Lib", "EXPORTS Type;\nType ::= NULL\nB ::= Type")}});
  files.rename(kMain, "a", "Kind", kNoCancel);
  CHECK(files.main().textDocument().getText() ==
        module("Main",
               "IMPORTS Kind FROM Lib;\n"
               "A ::= SEQUENCE { a Kind, b Lib.Kind }"));
  CHECK(files.at(kLib).document->textDocument().getText() ==
        module("Lib", "EXPORTS Kind;\nKind ::= NULL\nB ::= Kind"));
  ct::expectRename(services,
                   {.text = module("M",
                                   "<|E|> ::= NULL\nP {E} ::= SEQUENCE OF E\n"
                                   "A ::= <|<|>E|>"),
                    .newName = "F"});
}

// A check reads a type through the assignments of other modules.
void a_change_reaches_the_modules_behind_an_alias() {
  constexpr std::string_view kMid = "file:///asn/mid.asn";
  const auto lib = [](std::string_view type) {
    return module("Lib", "C ::= " + std::string(type));
  };
  World files;
  files.write({{kMain, module("Main",
                              "IMPORTS A FROM Mid;\n"
                              "T ::= [0] IMPLICIT A")},
               {kMid, module("Mid", "IMPORTS C FROM Lib;\nA ::= C")},
               {kLib, lib("CHOICE { a INTEGER }")}});
  CHECK(files.main().diagnostics.size() == 1);
  files.write({{kLib, lib("INTEGER")}});
  CHECK(files.main().diagnostics.empty());
  files.write({{kLib, lib("CHOICE { a INTEGER }")}});
  CHECK(files.main().diagnostics.size() == 1);
}

void completion_offers_the_names_in_scope() {
  World files;
  files.write({{kLib, module("Lib",
                             "Type ::= NULL\nHidden ::= NULL\n"
                             "v INTEGER ::= 1")}});
  const auto offers = [](std::string body, std::vector<std::string> wanted,
                         std::vector<std::string> unwanted) {
    ct::expectCompletion(
        services, ct::ExpectedCompletionCallback{
                      .text = module("Main", body),
                      .assertion =
                          [&](const cursiv::lsp::CompletionList& list) {
                            for (const auto& name : wanted)
                              CHECK(ct::offers(list, name));
                            for (const auto& name : unwanted)
                              CHECK(!ct::offers(list, name));
                          },
                      .parseOptions = {.documentUri = std::string(kMain)}});
  };
  offers(
      "IMPORTS Type, v FROM Lib;\nLocal ::= NULL\nn INTEGER ::= 2\n"
      "P {E} ::= SEQUENCE OF <|>",
      {"Type", "Local", "E"}, {"Hidden", "Lib.Type", "n", "v"});
  offers("IMPORTS Type, <|> FROM Lib;", {"Hidden", "v"}, {"Lib.Type"});
  files.write(
      {{"file:///asn/mid.asn", module("Mid", "IMPORTS Hidden FROM Lib;")}});
  offers("IMPORTS Hidden FROM Mid;\nP ::= <|>", {"Hidden"}, {"Type"});
  offers("A ::= Lib.<|>", {"Type", "Hidden"}, {"Lib.Type"});
}

// Only example2.asn has an unknown name: a type of the other module of the
// file, which it does not import.
void the_examples_link() {
  World files;
  std::vector<std::string> uris;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    uris.push_back(cursiv::pathToFileUri(entry.path().string()));
    files.write({{uris.back(), ct::readFile(entry.path().string())}});
  }
  CHECK(!uris.empty());
  for (const std::string& uri : uris) {
    const auto& document = *files.at(uri).document;
    const bool broken = uri.ends_with("/example2.asn");
    CHECK(std::ranges::any_of(document.diagnostics, [](const auto& entry) {
            return entry.message.starts_with("Could not resolve");
          }) == broken);
    if (broken) ct::expectIssue(document, {.message = unresolved("MyTypes")});
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_its_declaration();
  an_unknown_name_is_an_error();
  a_built_in_type_and_a_value_are_quiet();
  a_module_sees_the_names_it_imports();
  a_module_sees_no_other_name();
  a_module_hands_on_the_names_it_imports();
  a_missing_module_is_not_reported();
  a_rename_reaches_the_modules_that_import();
  a_change_reaches_the_modules_behind_an_alias();
  completion_offers_the_names_in_scope();
  the_examples_link();
  return ct::report("asn_references_test");
}
