// How the names of types link, in one file and through `import`, and what the
// editor makes of those links.

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "cto/LspModule.hpp"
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

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;
using cursiv::kNoCancel;

const auto language =
    cursiv::createLspLanguage<cto::CtoServices, cto::CtoSharedServices,
                              cto::install_core_module,
                              cto::install_lsp_module>();
const cto::CtoServices& services = language.language;

constexpr std::string_view kMain = "file:///my%20app/main.cto";
constexpr std::string_view kShared = "file:///my%20app/shared.cto";

std::string unresolved(std::string_view name,
                       std::string_view type = "Declaration") {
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
  // A type may be used before its declaration.
  for (const std::string use :
       {"concept A { o <|>T f }", "concept A { o <|>T[] f optional }",
        "asset A { --> <|>T f }", "concept A extends <|>T {}",
        "map M { o <|>T o String }", "map M { o String o <|>T }",
        "map M { o String --> <|>T }"})
    ct::expectGoToDefinition(
        services, {.text = "namespace n\n" + use + "\nconcept <|T|> {}"});
  for (const std::string declaration :
       {"enum <|T|> {}", "scalar <|T|> extends String",
        "map <|T|> { o String o String }", "participant <|T|> {}"})
    ct::expectGoToDefinition(services, {.text = "namespace n\n" + declaration +
                                                "\nconcept A { o <|>T f }"});
  ct::expectFindReferences(
      services, {.text = "namespace n\nconcept <|<|>T|> {}\n"
                         "concept A extends <|T|> { o <|T|> f --> <|T|> g }\n",
                 .includeDeclaration = true});
}

void an_unknown_type_is_an_error() {
  const auto result = ct::validationHelper(
      services,
      "namespace n\nenum E { o X }\n"
      "concept A extends E { o Missing a --> E b o String c }\n"
      "asset B extends Asset { --> Participant p }\n");
  ct::expectError(result, unresolved("E", "ClassDeclaration"), {.offset = 45});
  ct::expectError(result, unresolved("Missing"));
  ct::expectError(result, unresolved("E", "ClassDeclaration"), {.offset = 65});
  CHECK(result.diagnostics.size() == 3);
}

constexpr std::string_view kTypes =
    "namespace lib\nconcept <|t:T|> {}\nconcept <|u:U|> {}\n";

void imported_names_are_followed() {
  for (const std::string use : {"import lib.<|t>T\nconcept A { o T f }",
                                "import lib.T\nconcept A { o <|t>T f }",
                                "import lib.*\nconcept A { o <|t>T f }",
                                "import lib.{<|t>T}\nconcept A {}",
                                "import lib.{T}\nconcept A extends <|t>T {}",
                                "import lib.{T as V}\nconcept A { o <|t>V f }",
                                // An import names a type of another file.
                                "import lib.{<|t>T}\nconcept T {}"}) {
    World files;
    const std::string text = "namespace app\n" + use + "\n";
    files.write({{kShared, kTypes}, {kMain, text}});
    ct::expectNoIssues(files.main());
    files.expectDefinition(kMain, "t", kNoCancel);
  }
}

// As in Concerto, an import takes the name from the file's own type, and the
// last import of a name is the one in force.
void an_import_comes_first() {
  for (const std::string use :
       {"import lib.T\nconcept T {}\nconcept A { o <|t>T f }",
        "import lib.{T}\nconcept T {}\nconcept A { o <|t>T f }",
        "import lib.*\nconcept T {}\nconcept A { o <|t>T f }",
        "import far.T\nimport lib.T\nconcept A { o <|t>T f }",
        "import far.{T}\nimport lib.{T}\nconcept A { o <|t>T f }"}) {
    World files;
    files.write(
        {{kShared, kTypes},
         {"file:///my%20app/other.cto", "namespace far\nconcept T {}\n"},
         {kMain, "namespace app\n" + use + "\n"}});
    ct::expectNoIssues(files.main());
    files.expectDefinition(kMain, "t", kNoCancel);
  }
  // An import of the file's own namespace is accepted.
  World files;
  files.write({{kMain,
                "namespace app\nimport app.T\nconcept <|t:T|> {}\n"
                "concept A { o <|t>T f }\n"}});
  ct::expectNoIssues(files.main());
  files.expectDefinition(kMain, "t", kNoCancel);
}

void a_file_sees_only_what_it_imports() {
  World files;
  files.write({{kShared, kTypes},
               {"file:///my%20app/other.cto", "namespace far\nconcept W {}\n"},
               {kMain,
                "namespace app\nimport lib.{T as V}\n"
                "concept A { o T a o U b o W c }\n"}});
  for (const auto* const name : {"T", "U", "W"})
    ct::expectIssue(files.main(), {.message = unresolved(name)});
  CHECK(files.main().diagnostics.size() == 3);

  files.write(
      {{kMain,
        "namespace app\nimport lib.Gone\nimport lib.{No}\nimport lib\n"}});
  for (const auto* const name : {"lib.Gone", "No", "lib"})
    ct::expectIssue(files.main(), {.message = unresolved(name)});
  CHECK(files.main().diagnostics.size() == 3);
}

// A namespace that is not in the workspace may declare any of its names.
void a_missing_namespace_is_not_reported() {
  World files;
  files.write({{kMain,
                "namespace app\nimport lib.T\nimport more.{U}\nimport far.*\n"
                "concept A { o T a o U b o W c }\n"}});
  ct::expectNoIssues(files.main());
  files.write({{kShared, "namespace far\nconcept X {}\n"}});
  ct::expectIssue(files.main(), {.message = unresolved("W")});
  CHECK(files.main().diagnostics.size() == 1);
  files.write({{"file:///my%20app/other.cto", "namespace more\nenum X {}\n"}});
  ct::expectIssue(files.main(), {.message = unresolved("U")});
  files.write({{kMain, "namespace app\nconcept A { o T a }\n"}});
  ct::expectIssue(files.main(), {.message = unresolved("T")});
}

void an_edited_import_is_followed() {
  constexpr std::string_view kPlain = "namespace app\nconcept A { o T f }\n";
  World files;
  files.write({{kShared, kTypes}, {kMain, kPlain}});
  ct::expectIssue(files.main(), {.message = unresolved("T")});
  files.write(
      {{kMain, "namespace app\nimport lib.T\nconcept A { o <|t>T f }\n"}});
  ct::expectNoIssues(files.main());
  files.expectDefinition(kMain, "t", kNoCancel);
  files.write({{kMain, kPlain}});
  ct::expectIssue(files.main(), {.message = unresolved("T")});
}

void a_rename_keeps_imports_and_aliases() {
  ct::expectRename(
      services,
      {.text = "namespace n\nconcept <|A|> { o <|<|>A|> a }", .newName = "B"});

  World files;
  files.write(
      {{kShared, kTypes},
       {kMain,
        "namespace app\nimport <|long:lib.<|path>T|>\nimport lib.{U as V}\n"
        "concept A { o <|use>T a o <|alias>V b }\n"},
       {"file:///my%20app/other.cto",
        "namespace far\nimport lib.{T}\nconcept W extends T {}\n"},
       {"file:///spaced.cto",
        "namespace spaced\nimport lib . /* a.b */ <|T>T\n"
        "concept S { o T a }\n"}});
  const auto box = [&](std::string_view label) {
    return services.renameProvider->prepareRename(
        files.main(), files.at(kMain).lspRange(label).start, kNoCancel);
  };
  auto last = files.at(kMain).lspRange("long");
  last.start.character += 4;
  CHECK(box("path") == last);
  CHECK(!box("alias"));
  CHECK(!services.renameProvider->rename(
      files.main(), files.at(kMain).lspRange("alias").start, "Z", kNoCancel));
  ct::expectRename(
      services,
      {.text = "namespace n\nconcept A { o String <|<|>f|> }", .newName = "g"});
  CHECK(services.renameProvider->prepareRename(
      *files.at("file:///spaced.cto").document,
      files.at("file:///spaced.cto").lspRange("T").start, kNoCancel));
  files.rename(kMain, "use", "Kind", kNoCancel);
  files.rename(kShared, "u", "Unit", kNoCancel);
  CHECK(files.main().textDocument().getText() ==
        "namespace app\nimport lib.Kind\nimport lib.{Unit as V}\n"
        "concept A { o Kind a o V b }\n");
  CHECK(files.at("file:///my%20app/other.cto")
            .document->textDocument()
            .getText() ==
        "namespace far\nimport lib.{Kind}\nconcept W extends Kind {}\n");
  CHECK(files.at("file:///spaced.cto").document->textDocument().getText() ==
        "namespace spaced\nimport lib . /* a.b */ Kind\n"
        "concept S { o Kind a }\n");
}

void completion_offers_the_types_in_scope() {
  World files;
  files.write({{kShared, kTypes},
               {"file:///my%20app/other.cto",
                "namespace far\nconcept T {}\nconcept W {}\n"}});
  const auto offered = [&](std::string_view text,
                           std::vector<std::string> present,
                           std::vector<std::string> absent) {
    ct::expectCompletion(
        services, ct::ExpectedCompletionCallback{
                      .text = std::string(text),
                      .assertion =
                          [&](const cursiv::lsp::CompletionList& list) {
                            for (const auto& name : present)
                              CHECK(ct::offers(list, name));
                            for (const auto& name : absent)
                              CHECK(!ct::offers(list, name));
                          },
                      .parseOptions = {.documentUri = std::string(kMain)}});
  };
  offered(
      "namespace app\nimport lib.{T as V}\nconcept L {}\n"
      "concept A { o <|> f }\n",
      {"V", "L"}, {"T", "U", "W"});
  offered("namespace app\nimport lib.*\nconcept A { o <|> f }\n", {"T", "U"},
          {"W"});
  offered("namespace app\nimport lib.{<|>}\n", {"T", "U"}, {"W"});
  // `lib` declares no `W`, and no full name is offered.
  offered("namespace app\nimport lib.{W}\nconcept A { o <|> f }\n", {}, {"W"});
  offered("namespace app\nimport lib.*\nimport <|>\n", {}, {"T", "U"});
}

// `dom.cto` and `geo.cto` import types of files that are published elsewhere.
void the_examples_link() {
  World files;
  std::vector<std::string> uris;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    uris.push_back(cursiv::pathToFileUri(entry.path().string()));
    files.write({{uris.back(), ct::readFile(entry.path().string())}});
  }
  CHECK(!uris.empty());
  for (const std::string& uri : uris)
    CHECK(files.at(uri).document->hasLinkingErrors() ==
          (uri.ends_with("/dom.cto") || uri.ends_with("/geo.cto")));
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_its_declaration();
  an_unknown_type_is_an_error();
  imported_names_are_followed();
  an_import_comes_first();
  a_file_sees_only_what_it_imports();
  a_missing_namespace_is_not_reported();
  an_edited_import_is_followed();
  a_rename_keeps_imports_and_aliases();
  completion_offers_the_types_in_scope();
  the_examples_link();
  return ct::report("cto_references_test");
}
