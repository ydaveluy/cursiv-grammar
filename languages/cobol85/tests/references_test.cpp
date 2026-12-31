// How the data names of the data division link, and what the editor makes of
// those links.

#include <string>
#include <string_view>

#include "cobol85/LspModule.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<cobol85::Cobol85Services, cobol85::Cobol85SharedServices>
      language = cursiv::createLspLanguage<
          cobol85::Cobol85Services, cobol85::Cobol85SharedServices,
          cobol85::install_core_module, cobol85::install_lsp_module>();
  const cobol85::Cobol85Services& services = language.language;
  const cobol85::Cobol85SharedServices& shared = *language.shared;
};

// A program whose data division holds `data`.
std::string program(std::string_view data) {
  return "IDENTIFICATION DIVISION.\nPROGRAM-ID. T.\nDATA DIVISION.\n" +
         std::string(data) + "\nPROCEDURE DIVISION.\nSTOP RUN.\n";
}

std::string storage(std::string_view entries) {
  return program("WORKING-STORAGE SECTION.\n" + std::string(entries));
}

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to DataItem named '" + std::string(name) +
         "'.";
}

void each_clause_links() {
  const World world;
  for (const std::string& text : {
           // Any letter case.
           storage("01 <|Ws-Total|> PIC 9.\n01 X REDEFINES <|>WS-TOTAL PIC X."),
           // The last one above, of the same level.
           storage("01 A.\n05 Z PIC 9.\n05 Y REDEFINES Z PIC X.\n"
                   "01 B.\n05 <|Z|> PIC 9.\n05 Y REDEFINES <|>Z PIC X."),
           storage("01 G.\n05 <|B|> PIC X(9).\n05 C REDEFINES B.\n"
                   "10 B PIC X.\n05 E REDEFINES <|>B PIC 9."),
           storage("01 <|A|> PIC 9.\n1 B REDEFINES <|>A PIC X."),
           storage("05 <|S|> PIC X.\n05 S REDEFINES <|>S PIC 9."),
           storage("77 <|N|> PIC 9.\n77 M REDEFINES <|>n PIC X."),
           // RENAMES takes the items of its own record.
           storage("01 A.\n05 F PIC X.\n05 G PIC X.\n66 H RENAMES F THRU G.\n"
                   "01 B.\n05 <|F|> PIC X.\n05 G PIC X.\n"
                   "66 I RENAMES <|>F THRU G."),
           storage("01 A.\n05 F PIC X.\n05 G PIC X.\n01 B.\n05 F PIC X.\n"
                   "05 <|G|> PIC X.\n66 I RENAMES F THRU <|>G."),
           // DEPENDING ON may name an item below, or of a file.
           storage("01 T PIC X OCCURS 1 TO 9 DEPENDING ON <|>N.\n"
                   "77 <|N|> PIC 9."),
           program("FILE SECTION.\nFD F.\n01 R.\n05 <|C|> PIC 99.\n"
                   "WORKING-STORAGE SECTION.\n"
                   "01 T PIC X OCCURS 1 TO 9 DEPENDING ON <|>C."),
           program("COMMUNICATION SECTION.\nCD C FOR INPUT.\n01 <|R|> PIC 99.\n"
                   "WORKING-STORAGE SECTION.\n"
                   "01 T PIC X OCCURS 1 TO 9 DEPENDING ON <|>R."),
           // Each file record has its own fields.
           program("FILE SECTION.\nFD F.\n01 R.\n05 Z PIC 9.\n"
                   "05 Y REDEFINES Z PIC X.\nFD G.\n01 S.\n05 <|Z|> PIC 9.\n"
                   "05 Y REDEFINES <|>Z PIC X."),
       })
    ct::expectGoToDefinition(world.services, {.text = text});
}

void an_item_out_of_reach_is_unknown() {
  const World world;
  const struct {
    std::string text;
    const char* name;
  } cases[] = {
      {storage("01 E REDEFINES L PIC 9.\n01 L PIC X."), "L"},
      {storage("01 G.\n02 H.\n03 X PIC X.\n02 Y REDEFINES X PIC 9."), "X"},
      {storage("01 T PIC X OCCURS 1 TO 9 DEPENDING ON NONE."), "NONE"},
  };
  for (const auto& [text, name] : cases) {
    const auto result = ct::validationHelper(world.services, text);
    ct::expectError(result, unresolved(name));
    CHECK(result.diagnostics.size() == 1);
  }
  // CICS declares this one.
  CHECK(ct::validationHelper(
            world.services,
            program("LINKAGE SECTION.\n"
                    "01 A PIC X OCCURS 1 TO 9 DEPENDING ON EIBCALEN.\n"
                    "01 B PIC X OCCURS 1 TO 9 DEPENDING ON eibcalen."))
            .diagnostics.empty());
}

void references_are_found_and_rename_is_not_offered() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text =
           storage("01 A.\n05 Z PIC 9.\n05 Y REDEFINES Z PIC X.\n"
                   "01 B.\n05 <|<|>Z|> PIC 9.\n05 Y REDEFINES <|z|> PIC X."),
       .includeDeclaration = true});
  // The statements name items as plain text, so a rename would miss them.
  CHECK(world.services.renameProvider == nullptr);
}

void completion_offers_the_items_in_reach() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///other.cbl", storage("01 ELSEWHERE PIC X.")}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = storage("01 G.\n02 H.\n03 X PIC X.\n01 E REDEFINES <|>.\n"
                          "01 LATE PIC X."),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "G"));
            for (const char* const name : {"H", "X", "E", "LATE", "ELSEWHERE"})
              CHECK(!ct::offers(list, name));
          }});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = storage("01 T PIC X OCCURS 1 TO 9 DEPENDING ON <|>.\n"
                          "77 N PIC 9."),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "N"));
            CHECK(!ct::offers(list, "ELSEWHERE"));
          }});
  files.parse({{"file:///two.cbl",
                storage("01 T PIC X OCCURS 1 TO 9 DEPENDING ON ELSEWHERE.")}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.cbl").document,
                  {.message = unresolved("ELSEWHERE")});
}

void the_examples_link() {
  const World world;
  for (const auto* const path :
       {CURSIV_EXAMPLE_DIR "/example1.cbl", CURSIV_EXAMPLE_DIR "/library.cbl",
        CURSIV_TEST_DIR "/data-division.cbl",
        CURSIV_TEST_DIR "/procedure-division.cbl"}) {
    const auto result =
        ct::validationHelper(world.services, ct::readFile(path));
    for (const auto& diagnostic : result.diagnostics)
      CHECK(diagnostic.message.find("resolve reference") == std::string::npos);
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  each_clause_links();
  an_item_out_of_reach_is_unknown();
  references_are_found_and_rename_is_not_offered();
  completion_offers_the_items_in_reach();
  the_examples_link();
  return ct::report("cobol85_references_test");
}
