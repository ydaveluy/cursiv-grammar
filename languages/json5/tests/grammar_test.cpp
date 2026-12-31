// The smoke test of the language: every document in example/ parses clean (no
// recovery, no diagnostic -- the same verdict the cli prints "ok" for) and
// builds a Doc root.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "json5/CoreServices.hpp"
#include "json5/ast.hpp"
#include "whitespace_regressions.hpp"

namespace {

void decoded_values(const cursiv::Parser& parser) {
  const std::string source = R"json5({'\u0061':'A\n\x42\uD83D\uDE00\0Z\v',
  \u0062:'x\qz', Ⅰ:1, ᛮ:2, Ⅻ:3})json5";
  const auto result = cursiv::test::expectCleanParse(parser, source);

  const auto* doc = result.valueAs<json5::ast::Doc>();
  const auto* held = doc && doc->value
                         ? std::get_if<json5::ast::Value*>(&*doc->value)
                         : nullptr;
  const auto* object =
      held ? cursiv::ast_cast<json5::ast::Object>(*held) : nullptr;
  REQUIRE(object);
  REQUIRE(object->members.size() == 5);
  CHECK(object->members[0]->name == "a");
  CHECK(object->members[1]->name == "b");
  CHECK(object->members[2]->name == "Ⅰ");
  CHECK(object->members[3]->name == "ᛮ");
  CHECK(object->members[4]->name == "Ⅻ");
  const auto* a = std::get_if<std::string>(&object->members[0]->value);
  const auto* b = std::get_if<std::string>(&object->members[1]->value);
  REQUIRE(a);
  CHECK(*a == std::string_view("A\nB😀\0Z\v", 10));
  REQUIRE(b);
  CHECK(*b == "xqz");
  for (const std::string& newline :
       {std::string("\n"), std::string("\r\n"), std::string("\r"),
        std::string(" "), std::string(" ")}) {
    const std::string continued = "'one\\" + newline + "two'";
    const auto parsed = cursiv::test::expectCleanParse(parser, continued);
    const auto* root = parsed.valueAs<json5::ast::Doc>();
    const auto* text =
        root && root->value ? std::get_if<std::string>(&*root->value) : nullptr;

    REQUIRE(text);
    CHECK(*text == "onetwo");
  }
  // Hex escapes denote Unicode code points, including Latin-1 characters.
  const auto hex_result = cursiv::test::expectCleanParse(
      parser,
      R"json5({'\xE9':'\x80\xE9\xFF','\u00E9':'\u0080\u00E9\u00FF','é':'\0'})json5");
  const auto* hex_doc = hex_result.valueAs<json5::ast::Doc>();
  const auto* hex_held = hex_doc && hex_doc->value
                             ? std::get_if<json5::ast::Value*>(&*hex_doc->value)
                             : nullptr;
  const auto* hex_object =
      hex_held ? cursiv::ast_cast<json5::ast::Object>(*hex_held) : nullptr;

  REQUIRE(hex_object);
  REQUIRE(hex_object->members.size() == 3);
  const auto* hex_value =
      std::get_if<std::string>(&hex_object->members[0]->value);
  const auto* unicode_value =
      std::get_if<std::string>(&hex_object->members[1]->value);
  const auto* nul_value =
      std::get_if<std::string>(&hex_object->members[2]->value);
  REQUIRE(hex_value);
  CHECK(*hex_value == "\xc2\x80éÿ");
  REQUIRE(unicode_value);
  CHECK(*hex_value == *unicode_value);
  REQUIRE(nul_value);
  CHECK(*nul_value == std::string_view("\0", 1));
  for (const auto* member : hex_object->members) CHECK(member->name == "é");
  for (const std::string_view empty :
       {"", " ", "// comment", "/* comment */"}) {
    const auto parsed = parser.parse(empty, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  for (const std::string_view source :
       {"'\xff'", "\"\xed\xa0\x80\"", "'\\\xff'", "/*\xff*/null",
        "//\xff\nnull"}) {
    const auto parsed = parser.parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  cursiv::test::expectCleanParse(parser,
                                 "/* 😀 */{'é':'😀  '}// café");

  // ES5 IdentifierPart includes Mn/Mc and Nd, but not Me or No.
  for (const std::string_view source :
       {"{á:1}", "{aा:1}", "{a١:1}", R"({\u0041\u0301:1})"}) {
    cursiv::test::expectCleanParse(parser, source, source);
  }
  for (const std::string_view source : {"{a²:1}", "{a⃝:1}", R"({\u0030abc:1})",
                                        R"({a\u002D:1})", R"({a\u00B2:1})"}) {
    const auto parsed = parser.parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
}

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<json5::Json5CoreServices,
                               json5::Json5SharedCoreServices,
                               json5::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser, "[1e, 1e+, 0xFFFFFFFFFFFFFFFFFFFFFF]");

    bool incomplete = false, wide = false;
    for (const auto* node : audit_result.nodes())
      if (const auto* n = cursiv::ast_cast<json5::ast::Number>(node)) {
        incomplete = incomplete || n->text == "1e+";
        wide = wide || n->text == "0xFFFFFFFFFFFFFFFFFFFFFF";
      }
    REQUIRE(incomplete);
    REQUIRE(wide);
    const auto invalid = cursiv::test::validationHelper(
        audit_language.language, "[1e,1e+,-.2E-,0.E]");
    CHECK(invalid.diagnostics.size() == 4);
    const auto valid = cursiv::test::validationHelper(
        audit_language.language, "[0xE,-0Xfe,+0xEE,1e+2,-.2E-3,0.E2]");
    CHECK(valid.diagnostics.empty());
  }

  const auto language = cursiv::createLanguage<json5::Json5CoreServices,
                                               json5::Json5SharedCoreServices,
                                               json5::install_core_module>();
  decoded_values(*language.language.parser);
  json5_whitespace_regressions::run(*language.language.parser);

  std::vector<std::filesystem::path> files;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR})
    for (const auto& entry : std::filesystem::directory_iterator(dir))
      if (entry.is_regular_file() && entry.path().extension() == ".json5")
        files.push_back(entry.path());

  REQUIRE(!files.empty());

  for (const std::filesystem::path& path : files) {
    const std::string text = cursiv::test::readFile(path.string());
    if (path.filename() == "empty.json5") {
      const auto refused =
          language.language.parser->parse(text, cursiv::kNoCancel);
      CHECK(!refused.accepted || refused.cst().recovered() ||
            !refused.diagnostics.empty());
      continue;
    }
    // A diagnostic here is a document that does not belong in example/.
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, path.filename().string());

    const auto* const root = result.valueAs<json5::ast::Doc>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("json5_grammar_test");
}
