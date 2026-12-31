// How the names of types and constants link, and what the editor makes of
// those links.

#include <filesystem>
#include <string>
#include <vector>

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
#include "oncrpc/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;
using cursiv::kNoCancel;

const auto language = cursiv::createLspLanguage<
    oncrpc::OncrpcServices, oncrpc::OncrpcSharedServices,
    oncrpc::install_core_module, oncrpc::install_lsp_module>();
const oncrpc::OncrpcServices& services = language.language;

void a_type_links_to_its_declaration() {
  for (const std::string declaration :
       {"typedef int <|T|>;", "enum <|T|> { A };", "struct <|T|> { int i; };",
        "union <|T|> switch (int k) { case 1: void; };"})
    ct::expectGoToDefinition(
        services, {.text = declaration + "\nstruct S { <|>T value; };"});
  for (const std::string declaration :
       {"enum <|T|> { A };", "struct <|T|> { int i; };",
        "union <|T|> switch (int k) { case 1: void; };"})
    ct::expectGoToDefinition(
        services, {.text = declaration + "\nstruct S { " +
                           declaration.substr(0, declaration.find(' ')) +
                           " <|>T value; };"});
  // A type may be used before its declaration, and as an argument or result.
  ct::expectGoToDefinition(
      services,
      {.text = "program P { version V { <|>T f(int) = 1; } = 1; } = 1;\n"
               "typedef int <|T|>;"});
  // `struct` asks for the struct, not for the `typedef` of the same name.
  ct::expectGoToDefinition(services,
                           {.text = "typedef struct <|>node node;\n"
                                    "struct <|node|> { struct node *next; };"});
  ct::expectFindReferences(
      services, {.text = "struct <|<|>T|> { <|T|> *next; };\n"
                         "typedef <|T|> list<>;\n"
                         "program P { version V { <|T|> f(<|T|>) = 1; } = 1; "
                         "} = 1;\n",
                 .includeDeclaration = true});
}

void a_constant_links_to_its_declaration() {
  for (const std::string use :
       {"typedef int a[<|>N];", "typedef int a<<|>N>;", "const M = <|>N;",
        "enum E { X = <|>N };", "union U switch (int k) { case <|>N: void; };",
        "program P { version V { void f(void) = <|>N; } = 1; } = 1;",
        "program P { version V { void f(void) = 1; } = <|>N; } = 1;",
        "program P { version V { void f(void) = 1; } = 1; } = <|>N;"})
    ct::expectGoToDefinition(services, {.text = use + "\nconst <|N|> = 3;"});
  // The values of an enum, and the numbers of a program, are constants too.
  ct::expectGoToDefinition(
      services, {.text = "struct S { enum { <|LOW|>, HIGH } level; };\n"
                         "typedef int a[<|>LOW];"});
  for (const std::string text :
       {"program <|P|> { version V { void f(void) = 1; } = 1; } = 1;\n"
        "const X = <|>P;",
        "program P { version <|V|> { void f(void) = 1; } = 1; } = 1;\n"
        "const X = <|>V;",
        "program P { version V { void <|f|>(void) = 1; } = 1; } = 1;\n"
        "const X = <|>f;"})
    ct::expectGoToDefinition(services, {.text = text});
}

// A caret on a name that links nowhere.
void links_nowhere(std::string text) {
  ct::expectGoToDefinition(
      services,
      {.text = std::move(text), .rangeIndex = std::vector<std::size_t>{}});
}

void a_name_of_another_kind_or_place_does_not_link() {
  // `struct` and `enum` skip a `typedef` and a struct of the same name.
  links_nowhere("typedef int T;\nstruct S { struct <|>T *t; };");
  links_nowhere("struct K { int i; };\nstruct S { enum <|>K k; };");
  // Members and arguments declare nothing.
  links_nowhere("struct S { int field; };\nconst y = <|>field;");
  links_nowhere("struct S { int field; <|>field other; };");
  links_nowhere(
      "program P { version V { void f(int arg) = 1; } = 1; } = 1;\n"
      "const y = <|>arg;");
}

void an_unknown_name_is_not_reported() {
  const auto result = ct::validationHelper(
      services,
      "struct S { u_quad_t a; netbuf b; int c[MAXNAMELEN]; };\n"
      "union U switch (bool ok) { case TRUE: int v; case FALSE: void; };\n");
  CHECK(result.diagnostics.empty());
}

void a_file_sees_no_other_name() {
  ct::TestWorkspace files(*language.shared);
  files.parse({{"file:///x/other.x", "const <|n>N = 1;"},
               {"file:///x/main.x", "typedef int a[N];"}},
              kNoCancel);
  files.rename("file:///x/other.x", "n", "M", kNoCancel);
  CHECK(files.at("file:///x/main.x").document->textDocument().getText() ==
        "typedef int a[N];");
}

void a_rename_renames_every_use() {
  ct::expectRename(services,
                   {.text = "const <|N|> = 2;\ntypedef int a[<|<|>N|>];\n"
                            "union U switch (int k) { case <|N|>: void; };\n",
                    .newName = "SIZE"});
  ct::expectRename(services,
                   {.text = "struct <|S|> { struct <|<|>S|> *next; };\n",
                    .newName = "node"});
}

void completion_offers_the_names_in_scope() {
  const auto offers = [](std::string text, std::vector<std::string> wanted,
                         std::vector<std::string> unwanted) {
    ct::expectCompletion(
        services,
        ct::ExpectedCompletionCallback{
            .text = std::move(text),
            .assertion = [&](const cursiv::lsp::CompletionList& list) {
              for (const auto& name : wanted) CHECK(ct::offers(list, name));
              for (const auto& name : unwanted) CHECK(!ct::offers(list, name));
            }});
  };
  const std::string head =
      "const N = 1;\nstruct S { int field; };\ntypedef int T;\n"
      "enum E { RED };\n";
  offers(head + "struct U { <|> };", {"S", "T", "E"}, {"N", "field", "RED"});
  offers(head + "typedef int a[<|>];", {"N", "RED"}, {"S", "field"});
  offers(head + "struct U { struct <|> x; };", {"S"}, {"T", "E"});
}

void the_examples_link() {
  std::size_t files = 0;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    ++files;
    const auto result =
        ct::validationHelper(services, ct::readFile(entry.path().string()));
    CHECK(!result.document->hasLinkingErrors());
  }
  CHECK(files > 0);
}

}  // namespace

int main() {
  ct::countExpectations();
  a_type_links_to_its_declaration();
  a_constant_links_to_its_declaration();
  a_name_of_another_kind_or_place_does_not_link();
  an_unknown_name_is_not_reported();
  a_file_sees_no_other_name();
  a_rename_renames_every_use();
  completion_offers_the_names_in_scope();
  the_examples_link();
  return ct::report("oncrpc_references_test");
}
