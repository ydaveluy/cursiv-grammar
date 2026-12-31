// How the names of messages and enums link, in one file and through `import`,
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
#include "cursiv/navigation/RenameProvider.hpp"
#include "cursiv/rpc/RequestError.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/utils/UriUtils.hpp"
#include "cursiv/workspace/Document.hpp"
#include "protobuf/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;
using cursiv::kNoCancel;

const auto language = cursiv::createLspLanguage<
    protobuf::ProtobufServices, protobuf::ProtobufSharedServices,
    protobuf::install_core_module, protobuf::install_lsp_module>();
const protobuf::ProtobufServices& services = language.language;

constexpr std::string_view kMain = "file:///my%20app/api/main.proto";

std::string unresolved(std::string_view name,
                       std::string_view type = "MessageDef or EnumDef") {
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
  for (const std::string use :
       {"message M { <|>T f = 1; }", "message M { repeated <|>T f = 1; }",
        "message M { oneof o { <|>T f = 1; } }",
        "message M { map<int32, <|>T> f = 1; }"})
    for (const std::string declaration :
         {"message <|T|> {}", "enum <|T|> { Z = 0; }"})
      ct::expectGoToDefinition(services, {.text = declaration + "\n" + use});
  for (const std::string use : {"service S { rpc R(<|>T) returns (M); }",
                                "service S { rpc R(M) returns (stream <|>T); }",
                                "extend <|>T { optional int32 x = 100; }"})
    ct::expectGoToDefinition(
        services,
        {.text = "message <|T|> { extensions 100; }\nmessage M {}\n" + use});
  // A group declares a type too.
  ct::expectGoToDefinition(
      services,
      {.text =
           "message M { optional group <|G|> = 1 {} optional <|>G g = 2; }"});
}

// From the innermost message outwards, then by the parts of the package. The
// first part of a dotted name decides.
void a_name_is_read_from_the_inside_out() {
  ct::expectGoToDefinition(
      services, {.text = "message T {}\nmessage M { message <|T|> {} "
                         "<|>T f = 1; }\n"});
  ct::expectGoToDefinition(
      services, {.text = "message <|T|> {}\nmessage M { message T {} "
                         ".<|>T f = 1; }\n"});
  for (const std::string_view use :
       {"O.I", "q.O.I", "p.q.O.I", ".p.q.O.I", "O . /* c. */ I"})
    ct::expectGoToDefinition(
        services, {.text = "package p.q; message O { message <|I|> {} }\n"
                           "message M { <|>" +
                           std::string(use) + " f = 1; }\n"});
  // A field is no type, so the name of a field hides nothing.
  ct::expectGoToDefinition(
      services, {.text = "message <|T|> {}\nmessage M { int32 T = 1; "
                         "<|>T t = 2; }\n"});

  const auto result = ct::validationHelper(
      services,
      "syntax = \"proto3\";\n"
      "message A { message B {} }\n"
      "message O { message A {} A.B hidden = 1; .A.B b = 2; I i = 3; }\n"
      "message P { message I {} }\n"
      "enum E { Z = 0; }\n"
      "service S { rpc R(E) returns (Nope); }\n"
      "extend Gone { int32 x = 100; }\n"
      "message Q { enum A { Y = 0; } extend A { int32 y = 101; } }\n");
  ct::expectError(result, unresolved("A.B"));
  ct::expectError(result, unresolved("I"));
  ct::expectError(result, unresolved("E", "MessageDef"));
  ct::expectError(result, unresolved("Nope", "MessageDef"));
  ct::expectError(result, unresolved("Gone", "MessageDef"));
  // An enum of the same name stops the search, though `extend` wants a message.
  ct::expectError(result, unresolved("A", "MessageDef"));
  CHECK(result.diagnostics.size() == 6);
}

void imports_are_followed() {
  World files;
  files.write(
      {{kMain,
        "syntax = \"proto3\";\npackage x;\nimport \"api/types.proto\";\n"
        "import \"lib/all.proto\";\n"
        "message M { <|type>Type a = 1; y.<|deep>Deep b = 2; }\n"},
       {"file:///my%20app/api/types.proto",
        "syntax = \"proto3\";\npackage x;\nimport \"lib/hidden.proto\";\n"
        "message <|type:Type|> {}\n"},
       {"file:///my%20app/lib/all.proto",
        "syntax = \"proto3\";\nimport public \"lib/more.proto\";\n"},
       {"file:///my%20app/lib/more.proto",
        "syntax = \"proto3\";\npackage y;\nmessage <|deep:Deep|> {}\n"},
       {"file:///my%20app/lib/hidden.proto",
        "syntax = \"proto3\";\npackage x;\nmessage Hidden {}\n"},
       // A file that is not imported is not seen.
       {"file:///my%20app/other.proto",
        "syntax = \"proto3\";\nmessage Other {}\n"}});
  ct::expectNoIssues(files.main());
  for (const auto* const label : {"type", "deep"})
    files.expectDefinition(kMain, label, kNoCancel);

  // An import makes `x.y` a package, so `y.Deep` is looked for in `x.y` only.
  files.write(
      {{"file:///my%20app/api/nest.proto", "package x.y;\n"},
       {kMain,
        "syntax = \"proto3\";\npackage x;\nimport \"lib/more.proto\";\n"
        "import \"api/nest.proto\";\n"
        "message M { Hidden a = 1; Other b = 2; y.Deep c = 3; .y.Deep d = 4; }"
        "\n"}});
  for (const auto* const name : {"Hidden", "Other", "y.Deep"})
    ct::expectIssue(files.main(), {.message = unresolved(name)});
  CHECK(files.main().diagnostics.size() == 3);

  // The own package and a service are first parts too. `p.ab` is not in `p.a`.
  files.write(
      {{"file:///my%20app/api/own.proto",
        "package p.ab;\nimport public \"api/roots.proto\";\n"},
       {"file:///my%20app/api/roots.proto",
        "message y { message T {} }\nmessage S { message T {} }\n"},
       {"file:///my%20app/api/a.proto", "package a;\nmessage T {}\n"},
       {kMain,
        "syntax = \"proto3\";\npackage p.y;\nimport \"api/own.proto\";\nimport "
        "\"api/a.proto\";\n"
        "service S {}\nmessage M { y.T a = 1; S.T b = 2; a.T c = 3; }\n"}});
  for (const auto* const name : {"y.T", "S.T"})
    ct::expectIssue(files.main(), {.message = unresolved(name)});
  CHECK(files.main().diagnostics.size() == 2);
}

// An edit to an imported file relinks its importers.
void importers_follow_an_edit() {
  World files;
  const std::string middle = "file:///my%20app/api/middle.proto";
  files.write({{"file:///my%20app/api/last.proto", "message T {}\n"},
               {middle, "import public \"api/last.proto\";\n"},
               {kMain,
                "syntax = \"proto3\";\nimport \"api/middle.proto\";\n"
                "message M { T t = 1; }"}});
  ct::expectNoIssues(files.main());
  files.write({{middle, "import \"api/last.proto\";\n"}});
  ct::expectIssue(files.main(), {.message = unresolved("T")});
}

// A path found under two folders links to the nearest file and reports nothing.
void an_ambiguous_import_keeps_quiet() {
  World files;
  constexpr std::string_view kUse = "file:///my%20app/v1/use.proto";
  files.write(
      {{"file:///my%20app/common.proto", "message Money { extensions 100; }\n"},
       {std::string(kUse),
        "syntax = \"proto3\";\nimport \"common.proto\";\n"
        "message M { <|page>Page a = 1; Money b = 2; }\n"
        "extend Money { optional int32 x = 200; }\n"}});
  const cursiv::Document& use = *files.at(kUse).document;
  CHECK(use.diagnostics.size() == 2);
  files.write({{"file:///my%20app/v1/common.proto",
                "message <|page:Page|> {}\nmessage Money {}\n"}});
  ct::expectNoIssues(use);
  files.expectDefinition(kUse, "page", kNoCancel);
}

// While an import is missing, no name is reported: it could declare any.
void a_missing_import_keeps_quiet() {
  World files;
  files.write({{kMain,
                "syntax = \"proto3\";\nimport \"api/later.proto\";\n"
                "message M { Later a = 1; Never b = 2; }\n"}});
  ct::expectNoIssues(files.main());
  files.write({{"file:///my%20app/api/later.proto",
                "syntax = \"proto3\";\nmessage Later {}\n"}});
  ct::expectIssue(files.main(), {.message = unresolved("Never")});
  CHECK(files.main().diagnostics.size() == 1);
  // The same for a missing public import further on.
  files.write({{"file:///my%20app/api/later.proto",
                "import public \"api/gone.proto\";\nmessage Later {}\n"}});
  ct::expectNoIssues(files.main());
}

void a_rename_keeps_the_rest_of_the_name() {
  ct::expectFindReferences(
      services, {.text = "message <|<|>T|> { <|T|> next = 1; }\n"
                         "service S { rpc R(<|T|>) returns (<|.T|>); }\n",
                 .includeDeclaration = true});
  ct::expectRename(
      services, {.text = "message <|T|> { <|<|>T|> t = 1; }", .newName = "U"});
  ct::expectRename(services, {.text = "message T { <|>T t = 1; }",
                              .newName = "a.U",
                              .nameRefused = true});
  World files;
  files.write(
      {{kMain,
        "package <|package>p;\nimport \"api/shared.proto\";\n"
        "message M { Outer.<|part:Inner|> a = 1; .p.Outer.Inner.<|enum:Kind|> "
        "b "
        "= 2;\n"
        "  p.Outer . /* c */ Inner c = 3; Outer c2 = 4; }\n"},
       {"file:///my%20app/api/shared.proto",
        "package p;\nmessage <|outer>Outer {\n"
        "  message <|inner>Inner { enum <|kind>Kind { Z = 0; } Kind k = 1; }\n"
        "  Inner i = 1;\n}\n"}});
  // The edit box holds the last part only.
  const auto box = [&](std::string_view caret) {
    return services.renameProvider->prepareRename(
        files.main(), files.at(kMain).lspRange(caret).start, kNoCancel);
  };
  for (const auto* const part : {"part", "enum"})
    CHECK(box(part) == files.at(kMain).lspRange(part));
  // A package is written in parts, so it is not renamed.
  CHECK(!box("package"));
  bool refused = false;
  try {
    (void)services.renameProvider->rename(
        files.main(), files.at(kMain).lspRange("package").start, "q",
        kNoCancel);
  } catch (const cursiv::RequestError&) {
    refused = true;
  }
  CHECK(refused);

  files.rename("file:///my%20app/api/shared.proto", "outer", "Top", kNoCancel);
  files.rename("file:///my%20app/api/shared.proto", "inner", "Sub", kNoCancel);
  files.rename("file:///my%20app/api/shared.proto", "kind", "Sort", kNoCancel);
  CHECK(files.main().textDocument().getText() ==
        "package p;\nimport \"api/shared.proto\";\n"
        "message M { Top.Sub a = 1; .p.Top.Sub.Sort b = 2;\n"
        "  p.Top . /* c */ Sub c = 3; Top c2 = 4; }\n");
  CHECK(
      files.at("file:///my%20app/api/shared.proto")
          .document->textDocument()
          .getText() ==
      "package p;\nmessage Top {\n"
      "  message Sub { enum Sort { Z = 0; } Sort k = 1; }\n  Sub i = 1;\n}\n");
}

void completion_offers_the_types_in_reach() {
  World files;
  files.write({{"file:///my%20app/api/shared.proto",
                "package p.lib;\nmessage Type { enum Kind { Z = 0; } }\n"},
               {"file:///my%20app/api/other.proto", "message Unseen {}\n"}});
  ct::expectCompletion(
      services,
      ct::ExpectedCompletionCallback{
          .text =
              "package p;\nimport \"api/shared.proto\";\n"
              "message M { message Own {} <|> f = 1; }\nenum E { Z = 0; }\n",
          .assertion =
              [](const cursiv::lsp::CompletionList& list) {
                for (const auto* const name :
                     {"Own", "M", "E", "lib.Type", "lib.Type.Kind"})
                  CHECK(ct::offers(list, name));
                CHECK(!ct::offers(list, "Unseen"));
                CHECK(!ct::offers(list, "p.M"));
              },
          .parseOptions = {.documentUri = std::string(kMain)}});
}

// protoc finds the rpcs of a service before the types of the same name.
void an_rpc_hides_a_type_of_its_name() {
  const auto result = ct::validationHelper(
      services,
      "syntax = \"proto3\";\npackage p;\nmessage Login {}\nmessage Reply {}\n"
      "service Auth {\n  rpc Login(Login) returns (Reply);\n"
      "  rpc Reply(stream .p.Login) returns (Reply);\n"
      "  rpc Out(p.Login) returns (p.Reply);\n}\n"
      "service Other { rpc A(Login) returns (Reply); }\n");
  ct::expectError(result, unresolved("Login", "MessageDef"), {.offset = 91});
  ct::expectError(result, unresolved("Reply", "MessageDef"), {.offset = 107});
  CHECK(result.diagnostics.size() == 3);
  // Nor is it offered, from the file or from an import.
  World files;
  files.write({{"file:///my%20app/api/shared.proto",
                "message Get {}\nmessage Far {}\n"}});
  ct::expectCompletion(
      services,
      ct::ExpectedCompletionCallback{
          .text =
              "import \"api/shared.proto\";\nmessage Put {}\n"
              "message Item {}\nservice S {\n  rpc Get(Item) returns (Item);\n"
              "  rpc Put(<|>) returns (Item);\n}\n",
          .assertion =
              [](const cursiv::lsp::CompletionList& list) {
                CHECK(ct::offers(list, "Item"));
                CHECK(ct::offers(list, "Far"));
                CHECK(!ct::offers(list, "Get"));
                CHECK(!ct::offers(list, "Put"));
              },
          .parseOptions = {.documentUri = std::string(kMain)}});
}

// reserved.proto, a cut snippet, has an unknown name. The names that stay
// unlinked in the other two belong to imports that are not shipped.
void the_examples_link() {
  World files;
  std::vector<std::string> uris;
  for (const auto& entry :
       fs::recursive_directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (entry.path().extension() != ".proto") continue;
    uris.push_back(cursiv::pathToFileUri(entry.path().string()));
    files.write({{uris.back(), ct::readFile(entry.path().string())}});
  }
  CHECK(!uris.empty());
  for (const std::string& uri : uris) {
    const auto& document = *files.at(uri).document;
    const bool broken = uri.ends_with("/reserved.proto");
    CHECK(document.hasLinkingErrors() ==
          (broken || uri.ends_with("/example.proto") ||
           uri.ends_with("/helloworldreserved.proto")));
    if (broken)
      ct::expectIssue(document, {.message = unresolved("TestStatus")});
    for (const auto& diagnostic : document.diagnostics)
      CHECK(broken || !diagnostic.message.starts_with("Could not resolve"));
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_its_declaration();
  a_name_is_read_from_the_inside_out();
  imports_are_followed();
  a_missing_import_keeps_quiet();
  importers_follow_an_edit();
  an_ambiguous_import_keeps_quiet();
  a_rename_keeps_the_rest_of_the_name();
  completion_offers_the_types_in_reach();
  an_rpc_hides_a_type_of_its_name();
  the_examples_link();
  return ct::report("protobuf_references_test");
}
