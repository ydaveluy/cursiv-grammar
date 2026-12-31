// How the names of tables, structs, enums and unions link, by namespace and
// through `include`, and what the editor makes of those links.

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
#include "cursiv/navigation/RenameProvider.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/Document.hpp"
#include "flatbuffers/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;
using cursiv::kNoCancel;

const auto language = cursiv::createLspLanguage<
    flatbuffers::FlatbuffersServices, flatbuffers::FlatbuffersSharedServices,
    flatbuffers::install_core_module, flatbuffers::install_lsp_module>();
const flatbuffers::FlatbuffersServices& services = language.language;

constexpr std::string_view kMain = "file:///my%20app/main.fbs";
constexpr std::string_view kShared = "file:///my%20app/shared.fbs";

std::string unresolved(
    std::string_view name,
    std::string_view type = "TypeDecl or EnumDecl or UnionDecl") {
  return "Could not resolve reference to " + std::string(type) + " named '" +
         std::string(name) + "'.";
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
  // A table may be used before its declaration.
  for (const std::string use : {"table S { f:<|>T; }", "table S { f:[<|>T]; }",
                                "struct S { f:[<|>T:3]; }", "union U { <|>T }",
                                "union U { alias: <|>T }", "root_type <|>T;",
                                "rpc_service R { M(<|>T):S; }\ntable S {}",
                                "rpc_service R { M(S):<|>T; }\ntable S {}"})
    ct::expectGoToDefinition(services, {.text = use + "\ntable <|T|> {}"});
  for (const std::string declaration : {"table <|T|> {}", "struct <|T|> {}",
                                        "enum <|T|>:int {}", "union <|T|> {}"})
    ct::expectGoToDefinition(services,
                             {.text = declaration + "\ntable S { f:<|>T; }"});
  ct::expectFindReferences(
      services, {.text = "table <|<|>T|> { next:<|T|>; }\n"
                         "union U { <|T|>, a:<|T|> }\nroot_type <|T|>;\n",
                 .includeDeclaration = true});
}

void a_name_is_read_from_its_namespace_outwards() {
  for (const std::string text :
       {"table T {}\nnamespace a; table T {}\n"
        "namespace a.b; table <|T|> {}\ntable S { f:<|>T; }\n",
        "namespace a; table <|T|> {}\nnamespace a.b; table S { f:<|>T; }\n",
        "table <|T|> {}\nnamespace a; table S { f:<|>T; }\n",
        "namespace a.b; table <|T|> {}\nnamespace a; table S { f:b.<|>T; }\n",
        // Only a table answers where one is expected.
        "table <|T|> {}\nnamespace a; enum T:int {}\nunion U { <|>T }\n",
        // A table used before its declaration may be in any namespace.
        "namespace a; table S { f:<|>T; }\nnamespace b; table <|T|> {}\n"})
    ct::expectGoToDefinition(services, {.text = text});
  const auto result = ct::validationHelper(
      services,
      "namespace a; table T {}\nnamespace b; table S { f:T; }\n"
      "namespace; table R { f:T; g:a.T; h:b.a.T; }\n"
      "namespace c; table Late {} namespace d; table U { f:Late; }\n");
  ct::expectError(result, unresolved("T"), {.offset = 49});
  ct::expectError(result, unresolved("T"), {.offset = 77});
  ct::expectError(result, unresolved("b.a.T"));
  ct::expectError(result, unresolved("Late"));
  CHECK(result.diagnostics.size() == 4);
}

// A file is read from the top, as flatc does.
void a_name_is_read_in_order() {
  for (const std::string text :
       {// A later type does not hide one already declared.
        "namespace a; table <|T|> {}\n"
        "namespace a.b; table S { f:<|>T; }\ntable T {}\n",
        // Else the first later table of that name.
        "namespace a; table S { f:<|>T; }\n"
        "namespace b; table <|T|> {}\nnamespace a; table T {}\n",
        "table S { f:b.<|>T; }\n"
        "namespace x; table T {}\nnamespace b; table <|T|> {}\n",
        "namespace a; table <|T|> { next:<|>T; }\n",
        // An enum comes before a table of a nearer namespace.
        "enum <|T|>:int {}\nnamespace a; table T {}\n"
        "table S { f:<|>T; }\n",
        // `root_type` takes the name as written first.
        "table <|T|> {}\nnamespace a; table T {}\nroot_type <|>T;\n"})
    ct::expectGoToDefinition(services, {.text = text});
  const auto result = ct::validationHelper(
      services,
      "table S { c:Color; u:U; }\nenum Color:int {}\nunion U { S }\n"
      "namespace a.b; table B {}\nnamespace a.b.c; root_type B;\n");
  ct::expectError(result, unresolved("Color"));
  ct::expectError(result, unresolved("U"));
  ct::expectError(result, unresolved("B", "TypeDecl"));
  CHECK(result.diagnostics.size() == 3);
}

void an_unknown_name_is_an_error() {
  const auto result = ct::validationHelper(
      services,
      "enum E:int {}\nunion U { E }\nroot_type E;\n"
      "rpc_service R { M(U):Missing; }\ntable S { a:Gone; b:[S]; c:int; }\n"
      "union V { s: string, t: S }\n");
  ct::expectError(result, unresolved("E", "TypeDecl"), {.offset = 24});
  ct::expectError(result, unresolved("E", "TypeDecl"), {.offset = 38});
  ct::expectError(result, unresolved("U", "TypeDecl"));
  ct::expectError(result, unresolved("Missing", "TypeDecl"));
  ct::expectError(result, unresolved("Gone"));
  CHECK(result.diagnostics.size() == 5);
}

void included_files_are_followed() {
  World files;
  files.write(
      {{kMain,
        "include \"shared.fbs\";\ninclude \"../lib/./units.fbs\";\n"
        "native_include \"missing.h\";\nnamespace app;\n"
        "table A { t:<|type>Type; u:units.<|unit>Unit; d:<|deep>Deep; }\n"},
       {kShared, "include \"sub/deep.fbs\";\ntable <|type:Type|> {}\n"},
       {"file:///my%20app/sub/deep.fbs",
        "include \"../shared.fbs\";\ntable <|deep:Deep|> {}\n"},
       {"file:///lib/units.fbs", "namespace units; struct <|unit:Unit|> {}"},
       // A file that nothing includes is not seen.
       {"file:///my%20app/other.fbs", "table Type {} table Other {}"}});
  ct::expectNoIssues(files.main());
  for (const auto* const label : {"type", "unit", "deep"})
    files.expectDefinition(kMain, label, kNoCancel);

  const std::string_view alone =
      "include \"shared.fbs\";\nnative_include \"missing.h\";\n"
      "table A { o:Other; }\n";
  files.write({{kMain, alone}});
  ct::expectIssue(files.main(), {.message = unresolved("Other")});
  CHECK(files.main().diagnostics.size() == 1);
  // The file itself includes one more.
  files.write({{kMain, "include \"other.fbs\";\ntable A { o:Other; }\n"}});
  ct::expectNoIssues(files.main());
}

// A missing file may declare any name, so none is reported until it comes.
void a_missing_file_silences_unknown_names() {
  World files;
  files.write({{kMain, "include \"shared.fbs\";\ntable A { t:Type; }\n"},
               {kShared, "include \"deep.fbs\";\n"}});
  ct::expectNoIssues(files.main());
  files.write({{"file:///my%20app/deep.fbs", "table Other {}"}});
  ct::expectIssue(files.main(), {.message = unresolved("Type")});
  files.write({{"file:///my%20app/deep.fbs", "table Type {}"}});
  ct::expectNoIssues(files.main());

  // A file that now includes another one changes what its includers see.
  files.write({{"file:///my%20app/last.fbs", "table Late {}"},
               {kMain, "include \"shared.fbs\";\ntable A { t:Late; }\n"}});
  ct::expectIssue(files.main(), {.message = unresolved("Late")});
  files.write({{kShared, "include \"last.fbs\";\n"}});
  ct::expectNoIssues(files.main());
}

// An alias is a name of its own.
void a_union_alias_is_renamed() {
  ct::expectRename(
      services,
      {.text = "table T {}\nunion U { <|<|>a|>:T, b:string }", .newName = "c"});
}

void a_rename_keeps_the_namespace() {
  ct::expectRename(services,
                   {.text = "table <|A|> { a:<|<|>A|>; }", .newName = "B"});
  ct::expectRename(
      services,
      {.text = "table A { a:<|>A; }", .newName = "b.B", .nameRefused = true});

  World files;
  files.write({{kMain,
                "include \"shared.fbs\";\ntable A { t:ns.<|type>Type; }\n"
                "union U { <|long:ns.<|bare>Type|>, u:ns.Type }\n"},
               {kShared, "namespace ns; table Type { next:[Type]; }\n"}});
  auto box = files.at(kMain).lspRange("long");
  box.start.character += 3;
  CHECK(services.renameProvider->prepareRename(
            files.main(), files.at(kMain).lspRange("bare").start, kNoCancel) ==
        box);
  files.rename(kMain, "type", "Kind", kNoCancel);
  CHECK(files.main().textDocument().getText() ==
        "include \"shared.fbs\";\ntable A { t:ns.Kind; }\n"
        "union U { ns.Kind, u:ns.Kind }\n");
  CHECK(files.at(kShared).document->textDocument().getText() ==
        "namespace ns; table Kind { next:[Kind]; }\n");
}

void completion_offers_the_types_in_scope() {
  World files;
  files.write({{kShared, "namespace lib; table Shared {}\n"},
               {"file:///my%20app/other.fbs", "table Other {}"}});
  ct::expectCompletion(
      services, ct::ExpectedCompletionCallback{
                    .text = "include \"shared.fbs\";\nnamespace app;\n"
                            "table Local {} enum Kind:int {}\n"
                            "table S { f:<|> }\n",
                    .assertion =
                        [](const cursiv::lsp::CompletionList& list) {
                          CHECK(ct::offers(list, "Local"));
                          CHECK(ct::offers(list, "Kind"));
                          CHECK(ct::offers(list, "lib.Shared"));
                          CHECK(!ct::offers(list, "Other"));
                          CHECK(!ct::offers(list, "app.Local"));
                        },
                    .parseOptions = {.documentUri = std::string(kMain)}});
  // The names are written from the namespace around the caret.
  ct::expectCompletion(
      services, ct::ExpectedCompletionCallback{
                    .text = "namespace First; table A { a:int; }\n"
                            "namespace Mid; table M { x:<|> ; }\n"
                            "table M2 { y:M; }\n"
                            "namespace Last; table L { l:int; }\n",
                    .assertion = [](const cursiv::lsp::CompletionList& list) {
                      CHECK(ct::offers(list, "M"));
                      CHECK(ct::offers(list, "Last.L"));
                      CHECK(!ct::offers(list, "Mid.M"));
                      CHECK(!ct::offers(list, "L"));
                    }});
}

// Below the caret, only a table can be named, by its short or full name.
void completion_offers_what_can_stand_above() {
  ct::expectCompletion(
      services,
      ct::ExpectedCompletionCallback{
          .text = "namespace Game; enum Early:int {}\n"
                  "namespace Game.Ui; table Panel { x:<|> ; }\n"
                  "enum Late:int {} union Gear { Panel }\n"
                  "table Near {} namespace Game.Net; table Packet {}\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "Early"));
            CHECK(!ct::offers(list, "Late"));
            CHECK(!ct::offers(list, "Gear"));
            CHECK(ct::offers(list, "Near"));
            CHECK(ct::offers(list, "Game.Net.Packet"));
            CHECK(!ct::offers(list, "Net.Packet"));
          }});
}

// Some examples include files that are not in the folder: they are silent.
void the_examples_link() {
  World files;
  std::vector<std::string> uris;
  for (const auto& entry :
       fs::recursive_directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (entry.path().extension() != ".fbs") continue;
    uris.push_back(cursiv::pathToFileUri(entry.path().string()));
    files.write({{uris.back(), ct::readFile(entry.path().string())}});
  }
  CHECK(!uris.empty());
  for (const std::string& uri : uris)
    ct::expectNoIssues(*files.at(uri).document);
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_its_declaration();
  a_name_is_read_from_its_namespace_outwards();
  a_name_is_read_in_order();
  an_unknown_name_is_an_error();
  included_files_are_followed();
  a_missing_file_silences_unknown_names();
  a_union_alias_is_renamed();
  a_rename_keeps_the_namespace();
  completion_offers_the_types_in_scope();
  completion_offers_what_can_stand_above();
  the_examples_link();
  return ct::report("flatbuffers_references_test");
}
