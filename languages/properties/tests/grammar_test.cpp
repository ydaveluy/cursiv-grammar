
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "properties/CoreServices.hpp"
#include "properties/ast.hpp"
#include "value_regressions.hpp"
// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

namespace {

// A bare key has no value; a delimiter with nothing after it has an empty one.
template <class Language>
void checkEmptyValue(const Language& language) {
  using properties::ast::Document;
  using properties::ast::Entry;
  const cursiv::ParseResult result = language.language.parser->parse(
      "bare\nempty=\ncolon:\nfull=v\n", cursiv::kNoCancel);
  const Document* const document = result.valueAs<Document>();
  REQUIRE(document != nullptr);
  REQUIRE(document->rows.size() == 4);
  const auto value = [&](std::size_t row) {
    return std::get<Entry*>(document->rows[row])->value;
  };
  CHECK(!value(0).has_value() && value(1) == "" && value(2) == "" &&
        value(3) == "v");
}

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<properties::PropertiesCoreServices,
                             properties::PropertiesSharedCoreServices,
                             properties::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "key value\nkey\\u0061=one\nkeya=two\n");

    const auto* doc = r.valueAs<properties::ast::Document>();
    REQUIRE(doc);
    REQUIRE(doc->rows.size() == 3);
    const auto* one = std::get<properties::ast::Entry*>(doc->rows[0]);
    const auto* two = std::get<properties::ast::Entry*>(doc->rows[1]);
    CHECK(one->key == "key");
    CHECK(one->value == "value");
    CHECK(two->key == "keya");
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser, "face=\\uD83D\\uDE00\nlead=   value\n");

    const auto* doc = r.valueAs<properties::ast::Document>();
    REQUIRE(doc);
    REQUIRE(doc->rows.size() == 2);
    CHECK(std::get<properties::ast::Entry*>(doc->rows[0])->value == "😀");
    CHECK(std::get<properties::ast::Entry*>(doc->rows[1])->value == "value");
  }
}

namespace {

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<properties::PropertiesCoreServices,
                             properties::PropertiesSharedCoreServices,
                             properties::install_core_module>();

  value_regressions::run(language);

  int total = 0;

  for (const auto& entry :
       std::filesystem::directory_iterator(CURSIV_EXAMPLE_DIR)) {
    if (!entry.is_regular_file()) continue;
    ++total;
    const std::filesystem::path path = entry.path();

    const std::string text = cursiv::test::readFile(path.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<properties::ast::Document>();
    CHECK(root != nullptr);
  }

  checkEmptyValue(language);

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("properties_grammar_test");
}
