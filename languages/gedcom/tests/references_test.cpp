// How pointers link, and what the editor makes of those links.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "gedcom/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<gedcom::GedcomServices, gedcom::GedcomSharedServices>
      language = cursiv::createLspLanguage<
          gedcom::GedcomServices, gedcom::GedcomSharedServices,
          gedcom::install_core_module, gedcom::install_lsp_module>();
  const gedcom::GedcomServices& services = language.language;
  const gedcom::GedcomSharedServices& shared = *language.shared;
};

constexpr auto kUnknown = "Could not resolve reference to Line named '@F9@'.";

void a_pointer_links_to_its_record() {
  const World world;
  ct::expectGoToDefinition(
      world.services,
      {.text = "0 <|@F1@|> FAM\n0 @I1@ INDI\n1 FAMS @<|>F1@\n"});
  // A record may come after its use.
  ct::expectGoToDefinition(
      world.services,
      {.text = "0 @F1@ FAM\n1 HUSB @<|>I1@\n0 <|@I1@|> INDI\n"});
}

void uses_are_found_and_renamed() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = "0 <|<|>@F1@|> FAM\n1 NOTE @F1@ kept\n0 @I1@ INDI\n1 FAMS "
               "<|@F1@|>\n",
       .includeDeclaration = true});
  ct::expectRename(
      world.services,
      {.text = "0 <|@F1@|> FAM\n1 FAMC <|<|>@F1@|>\n", .newName = "@F7@"});
}

void a_missing_record_is_a_warning() {
  const World world;
  const auto result = ct::validationHelper(world.services, "0 HUSB @F9@\n");
  ct::expectWarning(result, kUnknown);
  CHECK(result.diagnostics.size() == 1);
  // Text, a date escape, the null pointer and continued text are no pointers
  // to a record.
  for (const auto* const value :
       {"NOTE see @F9@", "NOTE @F9@ and more", "NOTE @F9@ ", "NOTE @",
        "NOTE @F9", "NOTE @@F9@", "DATE @#DJULIAN@", "DATE @#DJULIAN@ 1700",
        "FAMS @VOID@", "CONT @F9@", "CONC @F9@"}) {
    const auto quiet = ct::validationHelper(
        world.services, std::string("0 @N1@ NOTE\n1 ") + value + "\n0 TRLR\n");
    CHECK(quiet.diagnostics.empty());
  }
}

void a_pointer_keeps_to_its_kind_of_record() {
  const World world;
  const std::string records =
      "0 @I1@ INDI\n0 @F1@ FAM\n0 @U1@ SUBM\n0 @S1@ SOUR\n";
  for (const auto* const use :
       {"FAMS @I1@", "FAMC @S1@", "HUSB @F1@", "WIFE @F1@", "CHIL @U1@",
        "ALIA @F1@", "SUBM @I1@", "ANCI @I1@", "DESI @I1@", "SOUR @I1@",
        "REPO @S1@", "NOTE @S1@", "OBJE @S1@", "SUBN @U1@"}) {
    const auto result = ct::validationHelper(
        world.services, records + "1 " + use + "\n0 TRLR\n");
    CHECK(result.diagnostics.size() == 1);
  }
  // `ASSO` and the tags that are not known take any record.
  for (const auto* const use :
       {"FAMS @F1@", "HUSB @I1@", "SUBM @U1@", "SOUR @S1@", "ASSO @U1@",
        "ASSO @I1@", "_LINK @F1@", "SNOTE @S1@"}) {
    const auto result = ct::validationHelper(
        world.services, records + "1 " + use + "\n0 TRLR\n");
    CHECK(result.diagnostics.empty());
  }
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = records + "0 @I2@ INDI\n1 FAMS <|>",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "@F1@"));
            CHECK(list.items.size() == 1);
          }});
}

void a_file_ignores_the_records_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.ged", "0 @F9@ FAM\n"},
               {"file:///two.ged", "0 HUSB @F9@\n"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.ged").document, {.message = kUnknown});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "0 @F1@ FAM\n0 @I1@ INDI\n1 ASSO <|>",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "@F1@"));
            CHECK(ct::offers(list, "@I1@"));
            CHECK(!ct::offers(list, "@F9@"));
          }});
}

void the_examples_link() {
  const World world;
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR "/example")) {
    const auto result = ct::validationHelper(
        world.services, ct::readFile(entry.path().string()));
    CHECK(result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  a_pointer_links_to_its_record();
  uses_are_found_and_renamed();
  a_missing_record_is_a_warning();
  a_pointer_keeps_to_its_kind_of_record();
  a_file_ignores_the_records_of_other_files();
  the_examples_link();
  return ct::report("gedcom_references_test");
}
