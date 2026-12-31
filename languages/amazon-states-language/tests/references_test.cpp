// How state names link: `Next`, `Default` and `StartAt` to a state of their own
// `States` object, and what the editor makes of those links.

#include <cstddef>
#include <filesystem>
#include <string>
#include <utility>

#include "amazonstateslanguage/LspModule.hpp"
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

namespace {

namespace ct = cursiv::test;
namespace asl = amazonstateslanguage;

using Language = cursiv::CoreLanguage<asl::AmazonStatesLanguageServices,
                                      asl::AmazonStatesLanguageSharedServices>;

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to State named '" + std::string(name) +
         "'.";
}

void each_use_links_to_its_state(const Language& language) {
  // StartAt, Next, Default, a Choice rule, a nested rule and a Catch.
  ct::expectFindReferences(language.language,
                           {.text = R"({"StartAt": <|"<|>A"|>, "States": {
  <|"A"|>: {"Type": "Choice", "Default": <|"A"|>, "Choices": [
    {"Not": {"Variable": "$.a", "IsNull": true, "Next": <|"A"|>},
     "Next": <|"A"|>}]},
  "B": {"Type": "Task", "Resource": "r", "Next": <|"A"|>,
        "Catch": [{"ErrorEquals": ["E"], "Next": <|"A"|>}]}}})",
                            .includeDeclaration = true});
  // Escapes spell the same name.
  ct::expectGoToDefinition(
      language.language,
      {.text =
           R"({"StartAt": "\u004<|>1", "States": {<|"A"|>: {"Type": "Succeed"}}})"});
}

void a_name_stays_in_its_states_object(const Language& language) {
  const auto* const text =
      R"({"StartAt": "P", "States": {
  "P": {"Type": "Parallel", "End": true, "Branches": [
    {"StartAt": "Out", "States": {"In": {"Type": "Pass", "Next": "P"}}},
    {"StartAt": "In", "States": {"Out": {"Type": "Succeed"}}}]},
  "Out": {"Type": "Pass", "Next": "In"}}})";
  const auto result = ct::validationHelper(language.language, text);
  std::string messages;
  for (const auto& diagnostic : result.diagnostics)
    messages += diagnostic.message + "\n";
  CHECK(result.diagnostics.size() == 4);
  for (const auto* const name : {"Out", "P", "In"})
    CHECK(messages.find(unresolved(name)) != std::string::npos);
  ct::expectGoToDefinition(
      language.language,
      {.text = R"({"StartAt": "S", "States": {"S": {"Type": "Map", "End": true,
  "ItemProcessor": {"StartAt": "<|>S",
    "States": {<|"S"|>: {"Type": "Succeed"}}}}}})"});
}

void rename_writes_the_name_as_a_string(const Language& language) {
  ct::expectRename(language.language,
                   {.text = R"({"StartAt": <|"<|>A"|>, "States": {
  <|"A"|>: {"Type": "Pass", "Next": "B"},
  "B": {"Type": "Pass", "Next": <|"A"|>}}})",
                    .newName = R"("C")"});

  // A name typed without quotes is quoted and escaped, known or not.
  for (const auto& [text, count] :
       {std::pair{R"({"StartAt": "A", "States": {"A": {"Type": "Succeed"}}})",
                  2},
        std::pair{R"({"StartAt": "N", "States": {"A": {"Type": "Succeed"}}})",
                  1}}) {
    const auto document = ct::parseHelper(language.language, text);
    const auto edit = language.language.renameProvider->rename(
        *document, {0, 13}, R"(say "hi")", cursiv::kNoCancel);
    REQUIRE(edit && edit->changes);
    const auto& edits = edit->changes->at(document->uri);
    REQUIRE(edits.size() == std::size_t(count));
    CHECK(edits.front().newText == R"("say \"hi\"")");
  }
}

void completion_offers_the_states_of_the_machine(const Language& language) {
  for (const auto* const typed : {R"(<|>)", R"("<|>")", R"("Se<|>")"}) {
    ct::expectCompletion(
        language.language,
        ct::ExpectedCompletionCallback{
            .text = std::string(R"({"StartAt": "First", "States": {
  "First": {"Type": "Pass", "Next": )") +
                    typed + R"(},
  "Second": {"Type": "Parallel", "Branches": [
    {"StartAt": "Inner", "States": {"Inner": {"Type": "Succeed"}}}]}}})",
            .assertion = [typed](const cursiv::lsp::CompletionList& list) {
              CHECK(ct::offers(list, "Second"));
              CHECK(!ct::offers(list, "Inner"));
              // The name replaces all of the string typed so far.
              const std::size_t replaced = std::string_view(typed).size() -
                                           std::string_view("<|>").size();
              for (const auto& item : list.items) {
                if (item.label != "Second") continue;
                const auto* const edit =
                    std::get_if<cursiv::TextEdit>(&*item.textEdit);
                REQUIRE(edit);
                CHECK(edit->newText == R"("Second")");
                CHECK(edit->range.end.character - edit->range.start.character ==
                      replaced);
              }
            }});
  }
}

void other_files_stay_out(const Language& language) {
  ct::TestWorkspace files(*language.shared);
  files.parse({{"file:///one.asl",
                R"({"StartAt": "A", "States": {"A": {"Type": "Succeed"}}})"},
               {"file:///two.asl",
                R"({"StartAt": "A", "States": {"B": {"Type": "Succeed"}}})"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.asl").document,
                  {.message = unresolved("A")});
}

void the_examples_link(const Language& language) {
  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    const auto result = ct::validationHelper(
        language.language, ct::readFile(entry.path().string()));
    CHECK(result.diagnostics.empty());
  }
}

}  // namespace

int main() {
  ct::countExpectations();
  const auto language =
      cursiv::createLspLanguage<asl::AmazonStatesLanguageServices,
                                asl::AmazonStatesLanguageSharedServices,
                                asl::install_core_module,
                                asl::install_lsp_module>();
  each_use_links_to_its_state(language);
  a_name_stays_in_its_states_object(language);
  rename_writes_the_name_as_a_string(language);
  completion_offers_the_states_of_the_machine(language);
  other_files_stay_out(language);
  the_examples_link(language);
  return ct::report("amazonstateslanguage_references_test");
}
