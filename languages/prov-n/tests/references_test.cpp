// How the prefix of a qualified name links to its declaration, and what the
// editor makes of those links.

#include <filesystem>
#include <string>
#include <string_view>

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
#include "provn/LspModule.hpp"

namespace {

namespace ct = cursiv::test;
namespace fs = std::filesystem;

struct World {
  cursiv::CoreLanguage<provn::ProvNServices, provn::ProvNSharedServices>
      language = cursiv::createLspLanguage<
          provn::ProvNServices, provn::ProvNSharedServices,
          provn::install_core_module, provn::install_lsp_module>();
  const provn::ProvNServices& services = language.language;
  const provn::ProvNSharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to PrefixDecl named '" +
         std::string(name) + "'.";
}

void a_prefix_links_to_its_declaration() {
  const World world;
  // In a name, a quoted name, a datatype and a relation; a bundle comes first
  // for its own names.
  for (const auto* const text :
       {"document prefix <|ex|> <urn:e:> entity(e<|>x:e1) endDocument",
        "document prefix <|ex|> <urn:e:> agent(a, [p='e<|>x:T']) endDocument",
        "document prefix <|ex|> <urn:e:> agent(a, [p=\"1\"%%e<|>x:t]) "
        "endDocument",
        "document prefix <|ex|> <urn:e:> e<|>x:rel(a) endDocument",
        "document prefix ex <urn:a:> bundle b prefix <|ex|> <urn:b:> "
        "entity(e<|>x:e) endBundle endDocument",
        "document prefix <|ex|> <urn:a:> bundle b entity(e<|>x:e) endBundle "
        "endDocument"})
    ct::expectGoToDefinition(world.services, {.text = text});
  ct::expectFindReferences(
      world.services,
      {.text = "document prefix <|<|>ex|> <urn:e:>\n"
               "used(<|ex:|>a, <|e<|>x:|>e, -, [<|ex:|>p='<|ex:|>v'])\n"
               "bundle b prefix ex <urn:b:> entity(ex:e) endBundle\n"
               "endDocument",
       .includeDeclaration = true});
}

void a_rename_keeps_the_colon() {
  const World world;
  // From a use and from the declaration, which has no colon.
  for (const auto* const text :
       {"document prefix ex <urn:e:> agent(<|at>ex:a, [ex:p=1]) "
        "endDocument",
        "document prefix <|at>ex <urn:e:> agent(ex:a, [ex:p=1]) "
        "endDocument"}) {
    ct::TestWorkspace files(world.shared);
    files.parse({{"file:///a.provn", text}}, cursiv::kNoCancel);
    files.rename("file:///a.provn", "at", "new", cursiv::kNoCancel);
    CHECK(files.at("file:///a.provn").document->textDocument().getText() ==
          "document prefix new <urn:e:> agent(new:a, [new:p=1]) endDocument");
  }
  ct::expectRename(world.services,
                   {.text = "document prefix e<|>x <urn:e:> endDocument",
                    .newName = "a b",
                    .nameRefused = true});
}

void only_the_reserved_prefixes_need_no_declaration() {
  const World world;
  const auto result = ct::validationHelper(
      world.services,
      "document entity(no:e, [prov:label=\"a\"%%xsd:string]) endDocument");
  ct::expectError(result, unresolved("no:"), {.offset = 16, .length = 3});
  CHECK(result.diagnostics.size() == 1);
  // A prefix of a bundle stays in it.
  const auto inner = ct::validationHelper(
      world.services,
      "document entity(b:x) bundle b prefix b <urn:b:> entity(b:y) endBundle "
      "endDocument");
  CHECK(inner.diagnostics.size() == 1);
}

void a_file_sees_its_own_prefixes_only() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.provn", "document prefix ex <urn:e:> endDocument"},
               {"file:///two.provn", "document entity(ex:e) endDocument"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.provn").document,
                  {.message = unresolved("ex:")});
}

void completion_offers_the_prefixes_in_scope() {
  const World world;
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "document prefix ex <urn:e:> entity(<|>) bundle b "
                  "prefix in <urn:i:> endBundle endDocument",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "ex:"));
            CHECK(!ct::offers(list, "in:"));
          }});
}

void the_examples_link() {
  const World world;
  for (const auto& entry : fs::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    ct::expectNoIssues(result);
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_prefix_links_to_its_declaration();
  a_rename_keeps_the_colon();
  only_the_reserved_prefixes_need_no_declaration();
  a_file_sees_its_own_prefixes_only();
  completion_offers_the_prefixes_in_scope();
  the_examples_link();
  return ct::report("provn_references_test");
}
