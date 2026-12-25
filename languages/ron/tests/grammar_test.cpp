
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "native_followup.hpp"
#include "ron/CoreServices.hpp"
#include "ron/ast.hpp"
// The grammar's end to end check: every document under example/ and tests/
// parses clean, with no recovery, and builds a Document root.

#include <filesystem>
#include <iterator>
#include <string>

namespace {

void native_shapes(const cursiv::Parser& parser) {
  namespace ast = ron::ast;
  const std::string source = R"ron(#![enable(implicit_some)]
/* outer /* inner */ end */
Config2(élément2: "a\"b\n\u{1F600}", raw: r###"a"##b"###,
  character: '\u{1F600}', mode: r#type,
  numbers: [+1,-0xff,0o755,0b10_10,9_007_199_254_740_993,1_0.5e+1,2u8,inff64,NaNf32],
  keys: {true: 1, (1,2):3, [4]:5},
  bytes: [b"\x41\x00", b'A', br#"raw"#])
)ron";
  const auto parsed = cursiv::test::expectCleanParse(parser, source);

  const auto* doc = parsed.valueAs<ast::Document>();
  REQUIRE(doc);
  REQUIRE(doc->values.size() == 1);
  REQUIRE(doc->attributes.size() == 1);
  CHECK(doc->values[0]->classname == "Config2");
  const auto* held = std::get_if<ast::StructLit*>(&doc->values[0]->payload);
  const auto* body = held ? *held : nullptr;
  REQUIRE(body);
  REQUIRE(body->items.size() == 7);
  CHECK(body->items[0]->name == "élément2");
  const auto* text = std::get_if<std::string>(&body->items[0]->value->payload);
  const auto* raw = std::get_if<std::string>(&body->items[1]->value->payload);
  const auto* character =
      std::get_if<ast::CharLit*>(&body->items[2]->value->payload);
  const auto* mode = std::get_if<ast::Ident*>(&body->items[3]->value->payload);
  REQUIRE(text);
  CHECK(*text == "a\"b\n😀");
  REQUIRE(raw);
  CHECK(*raw == "a\"##b");
  REQUIRE(character);
  REQUIRE(*character);
  CHECK((*character)->text == "😀");
  REQUIRE(mode);
  REQUIRE(*mode);
  CHECK((*mode)->name == "type");
  const auto* numbers =
      std::get_if<ast::ListV*>(&body->items[4]->value->payload);
  const char* expected[] = {
      "+1",       "-0xff", "0o755",  "0b10_10", "9_007_199_254_740_993",
      "1_0.5e+1", "2u8",   "inff64", "NaNf32"};
  REQUIRE(numbers);
  REQUIRE(*numbers);
  REQUIRE((*numbers)->items.size() == std::size(expected));
  for (std::size_t i = 0; i < std::size(expected); ++i) {
    const auto* number =
        std::get_if<ast::Number*>(&(*numbers)->items[i]->payload);
    REQUIRE(number);
    REQUIRE(*number);
    CHECK((*number)->text == expected[i]);
  }
  const auto* keys = std::get_if<ast::MapLit*>(&body->items[5]->value->payload);
  REQUIRE(keys);
  REQUIRE(*keys);
  REQUIRE((*keys)->items.size() == 3);
  REQUIRE(std::holds_alternative<bool>((*keys)->items[0]->key->payload));
  REQUIRE(std::holds_alternative<ast::Tuple*>((*keys)->items[1]->key->payload));
  REQUIRE(std::holds_alternative<ast::ListV*>((*keys)->items[2]->key->payload));
  const auto* bytes = std::get_if<ast::ListV*>(&body->items[6]->value->payload);
  REQUIRE(bytes);
  REQUIRE(*bytes);
  REQUIRE((*bytes)->items.size() == 3);
  const auto* escaped = std::get_if<ast::Bytes*>(&(*bytes)->items[0]->payload);
  const auto* rawBytes = std::get_if<ast::Bytes*>(&(*bytes)->items[2]->payload);
  REQUIRE(escaped);
  REQUIRE(*escaped);
  CHECK((*escaped)->text == std::string_view("A\0", 2));
  REQUIRE(rawBytes);
  REQUIRE(*rawBytes);
  CHECK((*rawBytes)->text == "raw");
  const std::string comment = "// text\rignored\ntrue";
  const auto skipped = parser.parse(comment, cursiv::kNoCancel);
  const auto* result = skipped.valueAs<ast::Document>();
  CHECK(result && result->values.size() == 1 &&
        std::holds_alternative<bool>(result->values[0]->payload));
}

}  // namespace

static void audit_regression() {
  const auto language =
      cursiv::createLanguage<ron::RonCoreServices, ron::RonSharedCoreServices,
                             ron::install_core_module>();
  for (const auto* source :
       {R"("\u{110000}")", R"("\u{D800}")",
        R"("\u{100000000000000000000000000000000}")", R"("\u{0000000}")",
        R"("\xE9")", R"("\xC0\x80")", R"("\b")", R"("\f")"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(result.accepted);
    CHECK(!result.cst().recovered());
    REQUIRE(result.diagnostics.size() == 1);
    CHECK(result.diagnostics[0].kind ==
          cursiv::DiagnosticKind::ConversionError);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, R"(["\xC3\xA9", b"\xFF"])");
    const auto* doc = result.valueAs<ron::ast::Document>();
    const auto* list =
        doc && doc->values.size() == 1
            ? std::get_if<ron::ast::ListV*>(&doc->values[0]->payload)
            : nullptr;

    REQUIRE(list);
    REQUIRE(*list);
    REQUIRE((*list)->items.size() == 2);
    const auto* text = std::get_if<std::string>(&(*list)->items[0]->payload);
    const auto* bytes =
        std::get_if<ron::ast::Bytes*>(&(*list)->items[1]->payload);
    REQUIRE(text);
    CHECK(*text == "é");
    REQUIRE(bytes);
    REQUIRE(*bytes);
    CHECK((*bytes)->text == std::string_view("\xff", 1));
  }
  for (const auto* source : {"b'😀'", R"(b'\u{41}')"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto* source :
       {"", "// no root", "1 2", "1,", "[1,,2]", "(a:1,,b:2)", "{a:1,,b:2}",
        "[,]", "{,}", "(,)", "Named 1", "Named[1]"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const std::string& source :
       {std::string("\"a\\\n  \tb\""), std::string("\"a\\\r\n  \tb\"")}) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* doc = result.valueAs<ron::ast::Document>();
    const auto* text = doc && doc->values.size() == 1
                           ? std::get_if<std::string>(&doc->values[0]->payload)
                           : nullptr;

    REQUIRE(text);
    CHECK(*text == "ab");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "[]");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "{}");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "()");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "-1");
  }
  {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, "0xff");

    const auto* doc = r.valueAs<ron::ast::Document>();
    REQUIRE(doc);
    REQUIRE(doc->values.size() == 1);
    REQUIRE(std::holds_alternative<ron::ast::Number*>(doc->values[0]->payload));
    CHECK(std::get<ron::ast::Number*>(doc->values[0]->payload)->text == "0xff");
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser, "(x: 1, y: 2)");
  }
}

namespace {

void the_examples_parse() {
  namespace fs = std::filesystem;

  const auto language =
      cursiv::createLanguage<ron::RonCoreServices, ron::RonSharedCoreServices,
                             ron::install_core_module>();
  native_followup(*language.language.parser);
  native_shapes(*language.language.parser);

  int count = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const fs::directory_entry& entry : fs::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".ron")
        continue;
      const fs::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<ron::ast::Document>();
      REQUIRE(root != nullptr);
      ++count;
    }
  }
  CHECK(count != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("ron_grammar_test");
}
