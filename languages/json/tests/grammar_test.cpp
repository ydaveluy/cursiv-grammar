// The json conformance suite: every document under example/ and tests/ must
// parse without recovery and root a Doc.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "json/CoreServices.hpp"
#include "json/JsonString.hpp"
#include "json/ast.hpp"
#include "key_regressions.hpp"

namespace {

namespace fs = std::filesystem;

void check(const fs::path& file) {
  const std::string text = cursiv::test::readFile(file.string());
  CHECK(!text.empty());

  const auto language = cursiv::createLanguage<json::JsonCoreServices,
                                               json::JsonSharedCoreServices,
                                               json::install_core_module>();

  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, file.filename().string());

  const auto* const root = result.valueAs<json::ast::Doc>();
  CHECK(root != nullptr);
}

void the_examples_parse() {
  CHECK(json::decode_string(R"(\u0061)") == json::decode_string("a"));
  CHECK(json::decode_string(R"(\uD83D\uDE00)") == json::decode_string("😀"));

  {
    const auto audit_language =
        cursiv::createLanguage<json::JsonCoreServices,
                               json::JsonSharedCoreServices,
                               json::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "[1e-999,-1e-999,1e999]");

    const auto* doc = audit_result.valueAs<json::ast::Doc>();
    auto* const* root = std::get_if<json::ast::Value*>(&doc->value);
    const auto* array =
        root ? cursiv::ast_cast<json::ast::Array>(*root) : nullptr;
    REQUIRE(array);
    REQUIRE(array->items.size() == 3);
    CHECK(std::get<double>(array->items[0]) == 0);
    CHECK(std::get<double>(array->items[1]) == 0);
    REQUIRE(std::get<double>(array->items[2]) > 0);
    const auto duplicate = cursiv::test::validationHelper(
        audit_language.language, R"({"a":1,"\u0061":2})");
    const auto distinct = cursiv::test::validationHelper(
        audit_language.language, R"({"a":1,"b":2})");
    REQUIRE(duplicate.diagnostics.size() == 2);
    CHECK(distinct.diagnostics.empty());
    const auto repeated = cursiv::test::validationHelper(
        audit_language.language,
        R"({"a":1,"b":2,"\u0061":3,"b":4,"a":5,"nested":{"a":6}})");
    REQUIRE(repeated.diagnostics.size() == 5);
    for (const auto& diagnostic : repeated.diagnostics)
      CHECK(diagnostic.severity == cursiv::DiagnosticSeverity::Warning);
  }

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".json")
        continue;
      ++count;
      check(entry.path());
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  json_key_regressions::run();
  the_examples_parse();
  return cursiv::test::report("json_grammar_test");
}
