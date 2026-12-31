// How `Parent` links to `ID`, and what the editor makes of those links.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/ExpectedSymbols.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "gff3/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<gff3::Gff3Services, gff3::Gff3SharedServices> language =
      cursiv::createLspLanguage<gff3::Gff3Services, gff3::Gff3SharedServices,
                                gff3::install_core_module,
                                gff3::install_lsp_module>();
  const gff3::Gff3Services& services = language.language;
  const gff3::Gff3SharedServices& shared = *language.shared;
};

constexpr auto kUnknown =
    "Could not resolve reference to FeatureId named 'g9'.";

// A document of one feature line for each attribute column.
std::string gff(std::initializer_list<std::string_view> attributes) {
  std::string text = "##gff-version 3\n";
  for (const auto column : attributes)
    text.append("chr1\t.\tgene\t1\t9\t.\t+\t.\t").append(column).append("\n");
  return text;
}

void a_parent_links_to_its_feature() {
  const World world;
  for (const auto* const key : {"Parent", "Derives_from"})
    ct::expectGoToDefinition(
        world.services, {.text = gff({"ID=<|g1|>;Name=a",
                                      std::string(key) + "=x,<|>g1", "ID=x"})});
  // A feature may come after its use.
  ct::expectGoToDefinition(world.services,
                           {.text = gff({"Parent=<|>g1", "ID=<|g1|>"})});
}

// GenomeTools skips the blanks that may stand before a name after `;`.
void blanks_after_the_semicolon_are_skipped() {
  const World world;
  for (const std::string key : {"Parent", "Derives_from"})
    for (const std::string blanks : {" ", "  "})
      ct::expectGoToDefinition(
          world.services, {.text = gff({"Name=x;" + blanks + "ID=<|g1|>",
                                        "ID=m1;" + blanks + key + "=<|>g1"})});
  const auto parent =
      ct::validationHelper(world.services, gff({"Name=e; Parent=g9"}));
  ct::expectError(parent, kUnknown);
  CHECK(parent.diagnostics.size() == 1);
  const auto source =
      ct::validationHelper(world.services, gff({"Name=e; Derives_from=g9"}));
  ct::expectWarning(source, kUnknown);
  // The names are offered without blanks.
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = gff({"Name=e;<|>"}),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "ID"));
            for (const auto& item : list.items)
              CHECK(!item.label.starts_with(' '));
          }});
}

void uses_are_found_and_renamed() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = gff({"ID=<|<|>g1|>", "Name=g1;Parent=<|g1|>", "ID=<|g1|>"}),
       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = gff({"ID=<|g1|>", "Parent=<|<|>g1|>", "ID=<|g1|>"}),
                    .newName = "g2"});
  // The lines of a feature that nothing points at are renamed together.
  ct::expectRename(
      world.services,
      {.text = gff({"ID=<|<|>c1|>", "ID=<|c1|>", "ID=c2"}), .newName = "c3"});
}

void a_sequence_and_a_feature_are_renamed_apart() {
  const World world;
  ct::expectRename(world.services,
                   {.text = gff({"ID=chr1"}) + "##FASTA\n><|<|>chr1|>\nACGT\n",
                    .newName = "chr2"});
  ct::expectRename(world.services,
                   {.text = gff({"ID=<|<|>chr1|>"}) + "##FASTA\n>chr1\nACGT\n",
                    .newName = "chr2"});
}

// The outline shows a feature, not also its `ID` attribute.
void a_feature_is_listed_once() {
  const World world;
  ct::expectSymbols(world.services,
                    ct::ExpectedSymbolsList{.text = gff({"ID=g1;Name=a"}),
                                            .expectedSymbols = {"g1"}});
}

void a_missing_feature_is_reported() {
  const World world;
  const auto parent = ct::validationHelper(world.services, gff({"Parent=g9"}));
  ct::expectError(parent, kUnknown);
  CHECK(parent.diagnostics.size() == 1);
  const auto source =
      ct::validationHelper(world.services, gff({"Derives_from=g9"}));
  ct::expectWarning(source, kUnknown);
  CHECK(source.diagnostics.size() == 1);
  // Other attributes, an `ID` alone and an empty part of a list link nothing.
  CHECK(ct::validationHelper(world.services,
                             gff({"ID=g9;Alias=x;Name=y", "Parent=g9,"}))
            .diagnostics.empty());
}

void parents_and_ids_are_checked_like_values() {
  const World world;
  struct Case {
    std::string_view column;
    std::string_view code;
  };
  for (const Case c : {Case{"Parent=", "gff3.attribute"},
                       {"ID=", "gff3.attribute"},
                       {"ID=g1;Parent=g1,g%zz", "gff3.escape"},
                       {"ID=g%zz", "gff3.escape"},
                       {"ID=g1,a=b", "gff3.attribute-value"},
                       {"ID=a&b", "gff3.attribute-value"}}) {
    auto result = ct::validationHelper(world.services, gff({c.column}));
    std::erase_if(result.diagnostics, [](const cursiv::Diagnostic& d) {
      return cursiv::dataCode(d) == cursiv::kLinkingError;
    });
    REQUIRE(result.diagnostics.size() == 1);
    CHECK(result.diagnostics[0].code == c.code);
  }
  for (const auto* const column : {"ID=,x", "ID=,"})
    CHECK(ct::validationHelper(world.services, gff({column}))
              .diagnostics.empty());
}

void a_file_ignores_the_features_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.gff", gff({"ID=g9"})},
               {"file:///two.gff", gff({"Parent=g9"})}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.gff").document, {.message = kUnknown});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = gff({"ID=g1", "ID=", "Name=n", "Parent=<|>"}),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "g1"));
            CHECK(list.items.size() == 1);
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
  a_parent_links_to_its_feature();
  blanks_after_the_semicolon_are_skipped();
  uses_are_found_and_renamed();
  a_sequence_and_a_feature_are_renamed_apart();
  a_feature_is_listed_once();
  a_missing_feature_is_reported();
  parents_and_ids_are_checked_like_values();
  a_file_ignores_the_features_of_other_files();
  the_examples_link();
  return ct::report("gff3_references_test");
}
