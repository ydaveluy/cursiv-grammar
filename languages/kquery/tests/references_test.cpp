// How the names of arrays and labels link, and what the editor makes of those
// links.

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
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "kquery/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;
using cursiv::kNoCancel;

const auto language = cursiv::createLspLanguage<
    kquery::KqueryServices, kquery::KquerySharedServices,
    kquery::install_core_module, kquery::install_lsp_module>();
const kquery::KqueryServices& services = language.language;

std::string unresolved(std::string_view type, std::string_view name) {
  return "Could not resolve reference to " + std::string(type) + " named '" +
         std::string(name) + "'.";
}

const std::string kArray = "array <|a|>[4] : w32 -> w8 = symbolic\n";

void a_name_links_to_its_declaration() {
  for (const std::string use :
       {"(query [] (Read w8 0 <|>a))", "(query [] (Read w8 0 [1=2] @ <|>a))",
        "(query [] false [] [<|>a])"})
    ct::expectGoToDefinition(services, {.text = kArray + use});
  // A label of an expression, and one of an array version.
  ct::expectGoToDefinition(
      services, {.text = "(query [(Eq <|N|>:(Add w8 1 2) 3)] <|>N)"});
  ct::expectGoToDefinition(
      services, {.text = "array a[4] : w32 -> w8 = symbolic\n"
                         "(query [(Eq 0 (Read w8 0 <|U|>:[1=2] @ a))]\n"
                         "       (Eq 0 (Read w8 0 <|>U)))"});
  // A label written in a write is seen in the version behind it.
  ct::expectGoToDefinition(services,
                           {.text = "array a[4] : w32 -> w8 = symbolic\n"
                                    "(query [] (Read w8 0 [<|I|>:(w32 0)=1] @ "
                                    "[<|>I=2] @ a))"});
  // An array declared again, as in a log of queries.
  ct::expectGoToDefinition(services,
                           {.text = "array a[4] : w32 -> w8 = symbolic\n"
                                    "(query [] (Read w8 0 a))\n"
                                    "array <|a|>[2] : w32 -> w8 = [1 2]\n"
                                    "(query [] (Read w8 0 <|>a))"});
  ct::expectFindReferences(services,
                           {.text = "array <|<|>a|>[4] : w32 -> w8 = symbolic\n"
                                    "(query [] (Read w8 0 <|a|>) [] [<|a|>])",
                            .includeDeclaration = true});
}

void an_unknown_name_is_an_error() {
  const auto result = ct::validationHelper(
      services,
      "array a[4] : w32 -> w8 = symbolic\n"
      // Before its definition, in its own value, and in the wrong position.
      "(query [(Eq M M:1) (Eq 0 N:(Add w8 N 1)) (Eq 0 (Read w8 0 N))]\n"
      "       (Eq a U:(Read w8 0 V:[] @ a)))\n"
      // A label ends with its query.
      "(query [(Eq 0 M) (Eq 0 (Read w8 0 V))] false [] [b c])\n"
      "array b[4] : w32 -> w8 = symbolic\n");
  for (const auto* const name : {"M", "N", "a", "M"})
    ct::expectError(result, unresolved("NamedExpr", name));
  ct::expectError(result, unresolved("ArrayDecl or NamedVersion", "N"));
  ct::expectError(result, unresolved("ArrayDecl or NamedVersion", "V"));
  ct::expectError(result, unresolved("ArrayDecl", "b"));
  ct::expectError(result, unresolved("ArrayDecl", "c"));
  CHECK(result.diagnostics.size() == 8);
}

void a_file_sees_no_other_name() {
  ct::TestWorkspace files(*language.shared);
  files.parse({{"file:///x/other.kquery", "array a[1] : w32 -> w8 = symbolic"},
               {"file:///x/main.kquery", "(query [(Eq 1 2)] (Read w8 0 a))"}},
              kNoCancel, {.validation = true});
  CHECK(files.at("file:///x/main.kquery").document->diagnostics.size() == 1);
}

void a_rename_renames_every_use() {
  ct::expectRename(services,
                   {.text = "array <|a|>[4] : w32 -> w8 = symbolic\n"
                            "(query [] (Read w8 0 <|<|>a|>) [] [<|a|>])\n",
                    .newName = "data"});
  ct::expectRename(
      services,
      {.text = "(query [(Eq <|N|>:1 <|<|>N|>)] <|N|>)\n(query [] N:2)\n",
       .newName = "M"});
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
      "array a[4] : w32 -> w8 = symbolic\n"
      "(query [(Eq 0 (Read w8 E:0 U:[] @ a))] false)\n";
  offers(head + "(query [(Eq L:1 <|>)] false)", {"L"}, {"a", "E", "U"});
  offers(head + "(query [] (Read w8 0 <|>))", {"a"}, {"E", "U"});
  // Nothing declared below the caret is offered.
  offers(head +
             "(query [] (Read w8 0 <|>))\n"
             "array b[4] : w32 -> w8 = symbolic",
         {"a"}, {"b"});
}

// test1.kquery reads three arrays that it never declares.
void the_examples_link() {
  std::size_t files = 0;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    ++files;
    const auto result =
        ct::validationHelper(services, ct::readFile(entry.path().string()));
    const bool broken = entry.path().filename() == "test1.kquery";
    CHECK(result.diagnostics.size() == (broken ? 3U : 0U));
  }
  CHECK(files > 0);
}

}  // namespace

int main() {
  ct::countExpectations();
  a_name_links_to_its_declaration();
  an_unknown_name_is_an_error();
  a_file_sees_no_other_name();
  a_rename_renames_every_use();
  completion_offers_the_names_in_scope();
  the_examples_link();
  return ct::report("kquery_references_test");
}
