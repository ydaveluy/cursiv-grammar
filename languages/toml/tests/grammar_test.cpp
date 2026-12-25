#include "audit_regressions.hpp"
#include "value_regressions.hpp"
// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a Document at the root. One
// document's values are also read back, so a converter that silently drops
// or mis-converts a value would still fail this test.

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"
#include "toml/CoreServices.hpp"
#include "toml/ast.hpp"

namespace {

namespace fs = std::filesystem;
namespace ast = toml::ast;

const ast::KeyValue* find(const ast::Table& table, std::string_view key) {
  for (const ast::KeyValue* const kv : table.entries) {
    if (kv != nullptr && kv->key != nullptr && kv->key->parts.size() == 1 &&
        kv->key->parts[0] == key)
      return kv;
  }
  return nullptr;
}

const ast::Table* find(const ast::Document& doc, std::string_view key) {
  for (const ast::Table* const t : doc.tables) {
    if (t != nullptr && t->key != nullptr && t->key->parts.size() == 1 &&
        t->key->parts[0] == key)
      return t;
  }
  return nullptr;
}

// The values `test.toml` declares, read back through the AST rather than
// merely trusted to have parsed: a converter that silently yields the wrong
// value, or a converter that refuses, leaves the structural checks above
// none the wiser.
void check_test_toml_values(const ast::Document& doc) {
  const ast::Table* const root = doc.tables.empty() ? nullptr : doc.tables[0];
  REQUIRE(root != nullptr);
  const ast::KeyValue* const title = find(*root, "title");
  REQUIRE(title != nullptr);
  CHECK(std::get<std::string>(title->value) == "TOML Example");

  const ast::Table* const owner = find(doc, "owner");
  REQUIRE(owner != nullptr);
  const ast::KeyValue* const name = find(*owner, "name");
  REQUIRE(name != nullptr);
  CHECK(std::get<std::string>(name->value) == "Tom Preston-Werner");
  const ast::KeyValue* const dob = find(*owner, "dob");
  REQUIRE(dob != nullptr);
  REQUIRE(std::holds_alternative<ast::DateTime>(dob->value));
  CHECK(std::get<ast::DateTime>(dob->value).kind ==
        ast::DateTimeKind::OffsetDateTime);

  const ast::Table* const database = find(doc, "database");
  REQUIRE(database != nullptr);
  const ast::KeyValue* const enabled = find(*database, "enabled");
  REQUIRE(enabled != nullptr);
  CHECK(std::get<bool>(enabled->value) == true);
  const ast::KeyValue* const max = find(*database, "connection_max");
  REQUIRE(max != nullptr);
  CHECK(std::get<std::int64_t>(max->value) == 5000);
  const ast::KeyValue* const ports = find(*database, "ports");
  REQUIRE(ports != nullptr);
  REQUIRE(std::holds_alternative<ast::Array*>(ports->value));
  const ast::Array& ports_array = *std::get<ast::Array*>(ports->value);
  REQUIRE(ports_array.items.size() == 3);
  CHECK(std::get<std::int64_t>(ports_array.items[0]) == 8001);
  CHECK(std::get<std::int64_t>(ports_array.items[2]) == 8002);
}

void check_extra_toml_values(const ast::Document& doc) {
  const ast::Table* const numbers = find(doc, "numbers");
  REQUIRE(numbers != nullptr);
  const ast::KeyValue* const hex1 = find(*numbers, "hex1");
  REQUIRE(hex1 != nullptr);
  CHECK(std::get<std::int64_t>(hex1->value) == 0xDEADBEEF);
  const ast::KeyValue* const oct2 = find(*numbers, "oct2");
  REQUIRE(oct2 != nullptr);
  CHECK(std::get<std::int64_t>(oct2->value) == 0755);
  const ast::KeyValue* const bin1 = find(*numbers, "bin1");
  REQUIRE(bin1 != nullptr);
  CHECK(std::get<std::int64_t>(bin1->value) == 0xD6);

  const ast::Table* const floats = find(doc, "special-floats");
  REQUIRE(floats != nullptr);
  const ast::KeyValue* const plus_inf = find(*floats, "plus_inf");
  REQUIRE(plus_inf != nullptr);
  REQUIRE(std::get<double>(plus_inf->value) > 0);
  const ast::KeyValue* const minus_inf = find(*floats, "minus_inf");
  REQUIRE(minus_inf != nullptr);
  REQUIRE(std::get<double>(minus_inf->value) < 0);

  const ast::Table* const dates = find(doc, "dates");
  REQUIRE(dates != nullptr);
  const ast::KeyValue* const ld = find(*dates, "local_date");
  REQUIRE(ld != nullptr);
  REQUIRE(std::holds_alternative<ast::DateTime>(ld->value));
  CHECK(std::get<ast::DateTime>(ld->value).kind ==
        ast::DateTimeKind::LocalDate);
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<toml::TomlCoreServices,
                                               toml::TomlSharedCoreServices,
                                               toml::install_core_module>();

  int count = 0;
  for (const char* const dir :
       {CURSIV_EXAMPLE_DIR "/example", CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".toml")
        continue;
      ++count;
      const fs::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<ast::Document>();
      REQUIRE(root != nullptr);

      if (path.filename() == "test.toml") check_test_toml_values(*root);
      if (path.filename() == "extra.toml") check_extra_toml_values(*root);
    }
  }

  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  value_regressions::run();
  the_examples_parse();
  return cursiv::test::report("toml_grammar_test");
}
