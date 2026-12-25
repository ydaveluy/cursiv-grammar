// The smoke test of the language: parse every sample in tests/ and example/,
// and check each tree.

#include <filesystem>
#include <string>

#include "apt/CoreServices.hpp"
#include "apt/Word.hpp"
#include "apt/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<apt::AptCoreServices, apt::AptSharedCoreServices,
                             apt::install_core_module>();

  // APT 3.0.3 treats CR as field whitespace, while only LF ends a line.
  // ParseQuoteWord also keeps CR inside quotes and dequotes option names.
  const struct {
    const char* source;
    std::string_view optionName;
    std::string_view optionValue;
  } nativeCases[] = {
      {"deb https://example.org\rsuite main\n", {}, {}},
      {"\rdeb https://example.org suite main\n", {}, {}},
      {"deb [\"custom key\"=\"two words\"] https://example.org suite main\n",
       "custom key", "two words"},
      {"deb [label=\"a\rb\"] https://example.org suite main\n", "label",
       "a\rb"}};
  for (const auto& c : nativeCases) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, c.source, c.source);
    const auto* doc = result.valueAs<apt::ast::Document>();

    REQUIRE(doc);
    REQUIRE(doc->records.size() == 1);
    const auto* record = doc->records[0];
    CHECK(record->uri == "https://example.org");
    CHECK(record->distribution == "suite");
    REQUIRE(record->components.size() == 1);
    CHECK(record->components[0] == "main");
    if (!c.optionName.empty()) {
      REQUIRE(record->options.size() == 1);
      CHECK(apt::word_value(record->options[0]->name) == c.optionName);
      CHECK(apt::word_value(record->options[0]->value) == c.optionValue);
    }
  }
  {
    const auto result = language.language.parser->parse(
        "deb\rhttps://example.org suite main\n", cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  int total = 0;

  for (const char* dir : {CURSIV_TEST_DIR, CURSIV_EXAMPLE_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".list")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<apt::ast::Document>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("apt_grammar_test");
}
