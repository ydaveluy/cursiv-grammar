// How object numbers link, and what the editor makes of those links.

#include <array>
#include <filesystem>
#include <string>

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
#include "muddb/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<muddb::MuddbServices, muddb::MuddbSharedServices>
      language = cursiv::createLspLanguage<
          muddb::MuddbServices, muddb::MuddbSharedServices,
          muddb::install_core_module, muddb::install_lsp_module>();
  const muddb::MuddbServices& services = language.language;
  const muddb::MuddbSharedServices& shared = *language.shared;
};

constexpr auto kUnknown = "Could not resolve reference to Room named '9'.";

// The fields after the name and description, one line each.
enum Field { kLocation, kContents, kExits, kNext, kKey, kOwner = 9 };

// One object with `value` in one field and nothing in the other ones.
std::string object(std::string_view number, int field = kKey,
                   std::string_view value = "") {
  std::string text = std::string(number) + "\nname\ntext\n";
  for (int line = kLocation; line < 13; ++line)
    text.append(line == field ? value : std::string_view()).append("\n");
  return text;
}

std::string dump(const std::string& objects) {
  return objects + "***END OF DUMP***\n";
}

constexpr std::array kFields{kLocation, kContents, kExits, kNext, kKey, kOwner};

void every_field_links_to_its_object() {
  const World world;
  for (const auto field : kFields)
    ct::expectGoToDefinition(
        world.services,
        {.text = dump(object("#0", field, "<|>1") + object("<|#1|>"))});
  ct::expectGoToDefinition(
      world.services,
      {.text = dump(object("#0", kKey, "(<|>1&2)") + object("<|#1|>"))});
}

void uses_are_found_and_never_renamed() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = dump(object("#0", kLocation, "<|1|>") + object("<|<|>#1|>") +
                    object("#2", kKey, "(!<|1|>)")),
       .includeDeclaration = true});
  // A number is the place of the object in the dump: it is not renamed.
  CHECK(world.services.renameProvider == nullptr);
}

void a_missing_object_is_a_warning() {
  const World world;
  for (const auto field : kFields) {
    const auto result =
        ct::validationHelper(world.services, dump(object("#0", field, "9")));
    ct::expectWarning(result, kUnknown);
    CHECK(result.diagnostics.size() == 1);
  }
  // Negative numbers are fixed values.
  for (const auto field : kFields)
    CHECK(ct::validationHelper(world.services, dump(object("#0", field, "-1")))
              .diagnostics.empty());
  CHECK(
      ct::validationHelper(world.services, dump(object("#0", kLocation, "  ")))
          .diagnostics.empty());
}

void a_dump_ignores_the_objects_of_other_files() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///one.muddb", dump(object("#0") + object("#9"))},
               {"file:///two.muddb", dump(object("#0", kLocation, "9"))}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectIssue(*files.at("file:///two.muddb").document,
                  {.message = kUnknown});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = dump(object("#0", kLocation, "<|>") + object("#1")),
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "0"));
            CHECK(ct::offers(list, "1"));
            CHECK(!ct::offers(list, "9"));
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
  every_field_links_to_its_object();
  uses_are_found_and_never_renamed();
  a_missing_object_is_a_warning();
  a_dump_ignores_the_objects_of_other_files();
  the_examples_link();
  return ct::report("muddb_references_test");
}
