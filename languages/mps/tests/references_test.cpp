// How row names link to the ROWS section, and what the editor makes of those
// links.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/navigation/RenameProvider.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/WorkspaceManager.hpp"
#include "mps/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<mps::MpsServices, mps::MpsSharedServices> language =
      cursiv::createLspLanguage<mps::MpsServices, mps::MpsSharedServices,
                                mps::install_core_module,
                                mps::install_lsp_module>();
  const mps::MpsServices& services = language.language;
  const mps::MpsSharedServices& shared = *language.shared;

  World() {
    shared.workspaceManager->initializeWorkspace({}, cursiv::kNoCancel);
  }
};

void a_row_links_to_its_declaration() {
  const World world;
  for (const auto* const text : {
           "NAME T FREE\nROWS\n N COST\n L <|LIM|>\n"
           "COLUMNS\n X COST 1 LI<|>M 2\nENDATA\n",
           // Of two rows of one name, the first is the one lp_solve keeps.
           "NAME T FREE\nROWS\n L <|LIM|>\n G LIM\n"
           "COLUMNS\n X L<|>IM 2\nENDATA\n",
           "NAME T FREE\nROWS\n N <|COST|>\nCOLUMNS\n X COST 1\n"
           "QSECTION CO<|>ST\n X X 1\nENDATA\n",
       })
    ct::expectGoToDefinition(world.services, {.text = text});
}

void references_and_rename_reach_every_entry() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = "NAME T FREE\nROWS\n N COST\n L <|LIM|>\nCOLUMNS\n"
               " X COST 1 <|L<|>IM|> 2\n Y <|LIM|> 1\nQCMATRIX <|LIM|>\n"
               " X Y 1\nENDATA\n",
       .includeDeclaration = true});
  ct::expectRename(
      world.services,
      {.text = "NAME T FREE\nROWS\n L <|LIM|>\n L OTHER\nCOLUMNS\n"
               " X <|L<|>IM|> 2\n Y <|LIM|> 1\nRHS\n R <|LIM|> 4\n <|LIM|> 5\n"
               "RANGES\n R <|LIM|> 1 <|LIM|> 2\n R OTHER 3\nENDATA\n",
       .newName = "B"});
  // The RHS cards mean the first of two rows.
  ct::expectRename(
      world.services,
      {.text = "NAME T FREE\nROWS\n L LIM\n G <|L<|>IM|>\nCOLUMNS\n"
               " X LIM 2\nRHS\n R LIM 4\nENDATA\n",
       .newName = "OTHER"});
  // A set name, or a value, spelled as the row is left alone.
  ct::expectRename(world.services,
                   {.text = "NAME T FREE\nROWS\n N <|<|>1|>\nRHS\n 1 <|1|> 1\n"
                            "ENDATA\n",
                    .newName = "OBJ"});
}

// In the fixed format the new name takes the columns of the old one.
void rename_keeps_the_columns() {
  const World world;
  const auto document = ct::parseHelper(
      world.services,
      "NAME          T\nROWS\n N  COST\n L  A LIMIT\nCOLUMNS\n"
      "    X         A LIMIT              1   COST                 2\n"
      "RHS\n    R         A LIMIT              4\n"
      "ENDATA\n");
  // Typed alone, or over the whole field.
  for (const auto* const name : {"CAP", "  CAP     "}) {
    const auto edit = world.services.renameProvider->rename(
        *document, {.line = 3, .character = 5}, name, cursiv::kNoCancel);
    REQUIRE(edit && edit->changes);
    const auto& edits = edit->changes->at(document->uri);
    REQUIRE(edits.size() == 3);
    CHECK(edits[0].newText == "  CAP    ");
    CHECK(edits[1].newText == "  CAP     ");
    CHECK(edits[2].newText == "  CAP     ");
  }
}

void the_columns_of_a_quadratic_section_are_not_rows() {
  const World world;
  // A row and a column may share a name.
  ct::expectFindReferences(
      world.services,
      {.text = "NAME T FREE\nROWS\n N <|<|>X|>\nCOLUMNS\n X <|X|> 1\n"
               "QUADOBJ\n X X 1\nENDATA\n",
       .includeDeclaration = true});
  // So a column there is not renamed alone.
  const auto document = ct::parseHelper(
      world.services, "NAME T FREE\nROWS\n N C\nQUADOBJ\n X X 1\nENDATA\n");
  CHECK(!world.services.renameProvider->prepareRename(
      *document, {.line = 4, .character = 3}, cursiv::kNoCancel));
}

// lp_solve drops an unknown row in silence.
void an_unknown_row_is_not_reported() {
  const World world;
  ct::expectNoIssues(ct::validationHelper(
      world.services,
      "NAME T FREE\nROWS\n N COST\nCOLUMNS\n X NOPE 1\nQCMATRIX NOPE\n"
      " X X 1\nENDATA\n"));
}

void completion_offers_the_rows() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse(
      {{"file:///other.mps", "NAME O FREE\nROWS\n N ELSEWHERE\nENDATA\n"}},
      cursiv::kNoCancel);
  const std::string head = "NAME T FREE\nROWS\n N COST\n L LIM\nCOLUMNS\n";
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = head + " X <|> 1\nENDATA\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "COST"));
            CHECK(ct::offers(list, "LIM"));
            CHECK(!ct::offers(list, "ELSEWHERE"));
          }});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = head + " X COST 1\nQUADOBJ\n X <|> 1\nENDATA\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(!ct::offers(list, "COST"));
          }});
}

void the_examples_link() {
  const World world;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto document =
        ct::parseHelper(world.services, ct::readFile(entry.path().string()));
    CHECK(!document->hasLinkingErrors());
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_row_links_to_its_declaration();
  references_and_rename_reach_every_entry();
  rename_keeps_the_columns();
  the_columns_of_a_quadratic_section_are_not_rows();
  an_unknown_row_is_not_reported();
  completion_offers_the_rows();
  the_examples_link();
  return ct::report("mps_references_test");
}
