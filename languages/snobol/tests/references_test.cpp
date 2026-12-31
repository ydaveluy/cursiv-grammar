// How the labels of a goto link to their statement, and what the editor makes
// of those links.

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
#include "snobol/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

using Language =
    cursiv::CoreLanguage<snobol::SnobolServices, snobol::SnobolSharedServices>;

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Statement named '" +
         std::string(name) + "'.";
}

void a_goto_links_to_its_label(const Language& language) {
  // Every form of goto, in any letter case.
  ct::expectFindReferences(
      language.language, {.text = "<|LO<|>OP|> X 'a' :S(<|loop|>)F(<|Loop|>)\n"
                                  " X = 1 :(<|LOOP|>)\n :F(<|loop|>)\nEND\n",
                          .includeDeclaration = true});
  ct::expectRename(
      language.language,
      {.text = "<|one|> X 'a' :(<|O<|>NE|>)\nEND\n", .newName = "two"});
  // An indented statement has no label: `TEXT PAT` is not the label `TEXT`.
  ct::expectGoToDefinition(
      language.language,
      {.text = "          TEXT PAT :S(TE<|>XT)\n<|TEXT|> X 'a'\nEND\n"});
  // A line with only a name or a goto, in the first column, is a label.
  for (const auto* const text : {"<|done|>\n :(do<|>ne)\nEND\n",
                                 "<|again|> :(end)\n :S(<|>again)\nEND\n",
                                 " X = 1;<|next|>\n :(ne<|>xt)\nEND\n"})
    ct::expectGoToDefinition(language.language, {.text = text});
}

void an_unknown_label_is_a_warning(const Language& language) {
  const auto result = ct::validationHelper(
      language.language, " X = 1 :(missing)\n done\n :(done)\nEND\n");
  REQUIRE(result.diagnostics.size() == 2);
  CHECK(result.diagnostics[0].message == unresolved("missing"));
  CHECK(result.diagnostics[1].message == unresolved("done"));
  CHECK(result.diagnostics[0].severity == cursiv::DiagnosticSeverity::Warning);
  for (const auto* const name : {"RETURN", "freturn", "NReturn", "abort",
                                 "continue", "scontinue", "end"})
    CHECK(ct::validationHelper(language.language,
                               std::string(" :(") + name + ")\nEND\n")
              .diagnostics.empty());
}

void completion_offers_the_labels_of_the_file(const Language& language) {
  ct::TestWorkspace files(*language.shared);
  files.parse({{"file:///other.sno", "elsewhere X 'a'\nEND\n"}},
              cursiv::kNoCancel);
  ct::expectCompletion(
      language.language,
      ct::ExpectedCompletionCallback{
          .text = "here X 'a'\n :(<|>)\nEND\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "here"));
            CHECK(!ct::offers(list, "elsewhere"));
          }});
  files.parse({{"file:///two.sno", " :(elsewhere)\nEND\n"}}, cursiv::kNoCancel,
              {.validation = true});
  ct::expectIssue(*files.at("file:///two.sno").document,
                  {.message = unresolved("elsewhere")});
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
  const auto language = cursiv::createLspLanguage<
      snobol::SnobolServices, snobol::SnobolSharedServices,
      snobol::install_core_module, snobol::install_lsp_module>();
  a_goto_links_to_its_label(language);
  an_unknown_label_is_a_warning(language);
  completion_offers_the_labels_of_the_file(language);
  the_examples_link(language);
  return ct::report("snobol_references_test");
}
