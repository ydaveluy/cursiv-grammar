// How the names of types, services and constants link, in one file and through
// `include`, and what the editor makes of those links.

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
#include "thrift/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;
using cursiv::kNoCancel;

const auto language = cursiv::createLspLanguage<
    thrift::ThriftServices, thrift::ThriftSharedServices,
    thrift::install_core_module, thrift::install_lsp_module>();
const thrift::ThriftServices& services = language.language;

constexpr std::string_view kMain = "file:///my%20app/main.thrift";
constexpr std::string_view kShared = "file:///my%20app/shared.thrift";

std::string unresolved(std::string_view type, std::string_view name) {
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
  // A type may be used before its declaration, at any depth.
  ct::expectGoToDefinition(
      services, {.text = "struct A { 1: map<i32, list<Po<|>int>> points }\n"
                         "struct <|Point|> {}\n"});
  ct::expectGoToDefinition(services,
                           {.text = "service <|Base|> {}\n"
                                    "service Point extends B<|>ase {}\n"});
  ct::expectGoToDefinition(services,
                           {.text = "const i32 <|MAX|> = 3\n"
                                    "const list<i32> L = [M<|>AX]\n"});
  ct::expectGoToDefinition(
      services, {.text = "enum Color { RED, <|BLUE|> }\n"
                         "enum Other { BLUE }\n"
                         "struct S { 1: Color c = Color.B<|>LUE }\n"});
  for (const std::string declaration :
       {"typedef i32 <|T|>", "enum <|T|> {}", "senum <|T|> {}",
        "struct <|T|> {}", "union <|T|> {}", "exception <|T|> {}"})
    ct::expectGoToDefinition(
        services,
        {.text = declaration + "\nservice S { void f() throws (1: <|>T e) }"});
  ct::expectFindReferences(
      services, {.text = "struct <|<|>Point|> { 1: <|Point|> next }\n"
                         "service S { <|Point|> f(1: set<<|Point|>> p) }\n",
                 .includeDeclaration = true});
}

void an_unknown_type_or_service_is_an_error() {
  const auto result = ct::validationHelper(
      services,
      "service S extends T { Missing f() }\nstruct T { 1: S s 2: C c }\n"
      "const T C = {}\n");
  ct::expectError(result, unresolved("ServiceDef", "T"), {.offset = 18});
  ct::expectError(result, unresolved("TypeDefinition", "Missing"),
                  {.offset = 22, .length = 7});
  ct::expectError(result, unresolved("TypeDefinition", "S"));
  ct::expectError(result, unresolved("TypeDefinition", "C"));
  CHECK(result.diagnostics.size() == 4);
}

void an_unknown_constant_is_a_warning() {
  const auto result = ct::validationHelper(
      services,
      "enum A { X }\nenum B { Y }\nstruct S { 1: B b = A.Z 2: B c = Z }\n");
  ct::expectWarning(result, unresolved("ConstDef or EnumField", "A.Z"));
  ct::expectWarning(result, unresolved("ConstDef or EnumField", "Z"));
  CHECK(result.diagnostics.size() == 2);
}

void an_enum_value_links_through_the_expected_type() {
  ct::expectGoToDefinition(
      services, {.text = "enum Color { <|RED|> }\ntypedef Color Hue\n"
                         "const Hue A = Hue.R<|>ED\n"});
  World files;
  files.write({{kMain,
                "include \"shared.thrift\"\ntypedef shared.Grade Mark\n"
                "struct P { 1: shared.Level level }\n"
                "const Mark A = Mark.<|a>HIGH\n"
                "const list<set<Mark>> B = [[Other.<|b>HIGH]]\n"
                "const map<Mark, shared.Side> C = {X.<|c>LOW: X.<|d>LEFT}\n"
                "const P D = {\"level\": Mark.<|e>LOW}\n"
                "const Mark E = Mark.NOPE\n"
                "const Mark F = HIGH\n"},
               {kShared,
                "enum Level { <|a:HIGH|>, <|c:LOW|> }\ntypedef Level Grade\n"
                "enum Side { <|d:LEFT|> }\n"},
               // Another file of that name has its own values.
               {"file:///aaa/shared.thrift", "enum Level { HIGH, LOW }"}});
  // A value written without a dot is not read as one of the expected enum.
  for (const auto* const name : {"Mark.NOPE", "HIGH"})
    ct::expectIssue(files.main(),
                    {.message = unresolved("ConstDef or EnumField", name),
                     .severity = cursiv::DiagnosticSeverity::Warning});
  CHECK(files.main().diagnostics.size() == 2);
  for (const auto* const label : {"a", "c", "d"})
    files.expectDefinition(kMain, label, kNoCancel);
  files.rename(kShared, "a", "TOP", kNoCancel);
  CHECK(files.main().textDocument().getText().find("[[Other.TOP]]") !=
        std::string::npos);

  // Renaming the enum keeps what else is written before a value.
  files.write({{kMain,
                "enum <|enum>A { X, A }\ntypedef A T\nconst T t = A\n"
                "const T u = X\nconst A v = A.X\nconst T w = T.X\n"}});
  files.rename(kMain, "enum", "B", kNoCancel);
  CHECK(files.main().textDocument().getText() ==
        "enum B { X, A }\ntypedef B T\nconst T t = A\n"
        "const T u = X\nconst B v = B.X\nconst T w = T.X\n");
  // Typedefs that come back to one another have no type.
  for (const auto* const typedefs :
       {"typedef A A\n", "typedef B A\ntypedef A B\n",
        "typedef B A\ntypedef C B\ntypedef D C\ntypedef B D\n",
        "typedef B A\ntypedef C B\ntypedef D C\ntypedef D D\n"}) {
    const auto loop = ct::validationHelper(
        services, std::string(typedefs) + "const A x = q.y\n");
    ct::expectWarning(loop, unresolved("ConstDef or EnumField", "q.y"));
  }
  // A chain of typedefs of any length leads to its enum.
  std::string chain = "enum T0 { X }\n";
  for (int i = 1; i <= 40; ++i)
    chain +=
        "typedef T" + std::to_string(i - 1) + " T" + std::to_string(i) + "\n";
  ct::expectNoIssues(
      ct::validationHelper(services, chain + "const T40 x = T40.X\n"));
}

void a_change_reaches_the_files_behind_a_typedef() {
  constexpr std::string_view kUnits = "file:///my%20app/units.thrift";
  World files;
  files.write(
      {{kMain,
        "include \"shared.thrift\"\nconst shared.T V = X.<|typedef>HIGH\n"
        "const shared.S W = {\"level\": X.<|field>LOW}\n"},
       {kShared,
        "include \"units.thrift\"\ntypedef units.U T\n"
        "struct S { 1: units.U level }\n"},
       {kUnits, "include \"c.thrift\"\ntypedef c.Level U\n"},
       {"file:///my%20app/c.thrift", "enum Level { HIGH, LOW }"},
       {"file:///my%20app/d.thrift",
        "enum Level { <|typedef:HIGH|>, <|field:LOW|> }"}});
  files.write({{kUnits, "include \"d.thrift\"\ntypedef d.Level U\n"}});
  for (const auto* const label : {"typedef", "field"})
    files.expectDefinition(kMain, label, kNoCancel);
}

void a_constant_or_parent_declared_below_is_unknown() {
  const auto result =
      ct::validationHelper(services,
                           "const i32 A = LATER\nservice T extends U {}\n"
                           "const i32 LATER = LATER\nservice U extends U {}\n");
  ct::expectWarning(result, unresolved("ConstDef or EnumField", "LATER"),
                    {.offset = 14});
  ct::expectError(result, unresolved("ServiceDef", "U"), {.offset = 38});
  CHECK(result.diagnostics.size() == 4);
  ct::expectCompletion(
      services, ct::ExpectedCompletionCallback{
                    .text = "const i32 ONE = 1\nconst i32 x = <|>\n"
                            "const i32 LATER = 2\n",
                    .assertion = [](const cursiv::lsp::CompletionList& list) {
                      CHECK(ct::offers(list, "ONE"));
                      CHECK(!ct::offers(list, "x"));
                      CHECK(!ct::offers(list, "LATER"));
                    }});
}

void an_included_file_is_seen_through_its_name() {
  World files;
  files.write(
      {{kMain,
        "include \"shared.thrift\"\ninclude \"../lib/./v1/units.v2.thrift\"\n"
        "include \"/abs/shared.thrift\"\n"
        "struct A { 1: shared.<|type>Type t = shared.<|const>ONE\n"
        "  2: shared.Color c = shared.Color.<|value>RED\n"
        "  3: units.v2.<|unit>Unit u 4: shared.<|far>Far f }\n"
        "service S extends shared.<|service>Base {}\n"},
       {kShared,
        "struct <|type:Type|> {}\nconst i32 <|const:ONE|> = 1\n"
        "enum Color { <|value:RED|> }\nservice <|service:Base|> {}\n"},
       {"file:///lib/v1/units.v2.thrift", "typedef i32 <|unit:Unit|>"},
       {"file:///abs/shared.thrift", "struct <|far:Far|> {}"},
       // A file of the same name that is not included is not seen.
       {"file:///aaa/shared.thrift",
        "struct Type {}\nconst i32 ONE = 1\nenum Color { RED }\n"
        "service Base {}\n"}});
  ct::expectNoIssues(files.main());
  for (const auto* const label :
       {"type", "const", "value", "unit", "far", "service"})
    files.expectDefinition(kMain, label, kNoCancel);
}

void a_file_sees_no_other_name() {
  World files;
  files.write({{kMain,
                "include \"shared.thrift\"\n"
                "struct A { 1: Type a 2: deep.Type b 3: main.A c\n"
                "  4: other.Type d 5: shared.None e }\n"},
               {kShared, "include \"deep.thrift\"\nstruct Type {}"},
               {"file:///my%20app/deep.thrift", "struct Type {}"},
               {"file:///my%20app/other.thrift", "struct Type {}"}});
  for (const auto* const name :
       {"Type", "deep.Type", "main.A", "other.Type", "shared.None"})
    ct::expectIssue(files.main(),
                    {.message = unresolved("TypeDefinition", name),
                     .severity = cursiv::DiagnosticSeverity::Error});
  CHECK(files.main().diagnostics.size() == 5);
}

// The names of a file that nobody has loaded are not reported, until it comes.
void a_missing_file_is_not_reported() {
  World files;
  files.write({{kMain,
                "include \"shared.thrift\"\n"
                "struct A { 1: shared.Type a = shared.ONE 2: sharedType b }\n"
                "service S extends shared.Base {}\n"}});
  ct::expectIssue(files.main(),
                  {.message = unresolved("TypeDefinition", "sharedType")});
  CHECK(files.main().diagnostics.size() == 1);

  files.write({{kShared, "service Base {}"}});
  ct::expectIssue(files.main(),
                  {.message = unresolved("TypeDefinition", "shared.Type")});
  ct::expectIssue(files.main(), {.message = unresolved("ConstDef or EnumField",
                                                       "shared.ONE")});
  CHECK(files.main().diagnostics.size() == 3);

  // A document that has no file has no folder either.
  constexpr std::string_view unsaved = "untitled:new.thrift";
  files.write({{unsaved,
                "include \"shared.thrift\"\nstruct A { 1: shared.Type t }\n"}});
  ct::expectNoIssues(*files.at(unsaved).document);
}

void a_rename_keeps_the_rest_of_the_name() {
  ct::expectRename(services,
                   {.text = "struct <|A|> { 1: <|<|>A|> a }", .newName = "B"});
  ct::expectRename(services, {.text = "struct A { 1: <|>A a }",
                              .newName = "b.B",
                              .nameRefused = true});
  // A name that links to nothing is replaced as a whole.
  ct::expectRename(services,
                   {.text = "struct A { 1: <|a.<|>B|> a }", .newName = "A"});

  World files;
  files.write(
      {{kMain,
        "include \"shared.thrift\"\n"
        "struct A { 1: shared.<|type>Type t = shared.ONE\n"
        "  2: shared.Color c = shared.<|enum>Color.<|value:RED|>\n"
        "  3: <|unknown:shared.<|typo>None|> n (<|tag:cpp.<|note>type|>) }\n"},
       {kShared,
        "struct Type {}\nconst i32 ONE = 1\nenum <|enum>Color { RED, GREEN }\n"
        "const Color C = Color.RED\n"}});
  // The edit box holds what the new name replaces.
  const auto box = [&](std::string_view caret) {
    return services.renameProvider->prepareRename(
        files.main(), files.at(kMain).lspRange(caret).start, kNoCancel);
  };
  CHECK(box("enum") == files.at(kMain).lspRange("value"));
  CHECK(box("typo") == files.at(kMain).lspRange("unknown"));
  CHECK(box("note") == files.at(kMain).lspRange("tag"));

  files.rename(kMain, "type", "Kind", kNoCancel);
  files.rename(kShared, "enum", "Hue", kNoCancel);
  files.rename(kMain, "value", "BLUE", kNoCancel);
  files.rename(kMain, "note", "go.tag", kNoCancel);
  CHECK(files.main().textDocument().getText() ==
        "include \"shared.thrift\"\n"
        "struct A { 1: shared.Kind t = shared.ONE\n"
        "  2: shared.Hue c = shared.Hue.BLUE\n"
        "  3: shared.None n (go.tag) }\n");
  CHECK(files.at(kShared).document->textDocument().getText() ==
        "struct Kind {}\nconst i32 ONE = 1\nenum Hue { BLUE, GREEN }\n"
        "const Hue C = Hue.BLUE\n");
}

void completion_offers_the_names_in_scope() {
  World files;
  files.write({{kShared, "struct Type {}\nenum Color { RED }"},
               {"file:///my%20app/other.thrift", "struct Type {}"}});
  ct::expectCompletion(
      services, ct::ExpectedCompletionCallback{
                    .text = "include \"shared.thrift\"\n"
                            "struct Local { 1: <|> }\nconst i32 ONE = 1\n",
                    .assertion =
                        [](const cursiv::lsp::CompletionList& list) {
                          CHECK(ct::offers(list, "Local"));
                          CHECK(ct::offers(list, "shared.Type"));
                          CHECK(ct::offers(list, "shared.Color"));
                          CHECK(!ct::offers(list, "shared.Color.RED"));
                          CHECK(!ct::offers(list, "ONE"));
                          CHECK(!ct::offers(list, "Type"));
                          CHECK(!ct::offers(list, "other.Type"));
                        },
                    .parseOptions = {.documentUri = std::string(kMain)}});
  ct::expectCompletion(
      services, ct::ExpectedCompletionItems{
                    .text = "include \"shared.thrift\"\nenum Size { BIG }\n"
                            "const i32 ONE = S<|>\n",
                    .expectedItems = {"Size.BIG", "shared.Color.RED"},
                    .parseOptions = {.documentUri = std::string(kMain)}});
}

void the_examples_link() {
  World files;
  std::vector<std::string> uris;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    uris.push_back(cursiv::pathToFileUri(entry.path().string()));
    files.write({{uris.back(), ct::readFile(entry.path().string())}});
  }
  CHECK(!uris.empty());
  for (const std::string& uri : uris)
    CHECK(!files.at(uri).document->hasLinkingErrors());
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_its_declaration();
  an_unknown_type_or_service_is_an_error();
  an_unknown_constant_is_a_warning();
  an_enum_value_links_through_the_expected_type();
  a_change_reaches_the_files_behind_a_typedef();
  a_constant_or_parent_declared_below_is_unknown();
  an_included_file_is_seen_through_its_name();
  a_file_sees_no_other_name();
  a_missing_file_is_not_reported();
  a_rename_keeps_the_rest_of_the_name();
  completion_offers_the_names_in_scope();
  the_examples_link();
  return ct::report("thrift_references_test");
}
