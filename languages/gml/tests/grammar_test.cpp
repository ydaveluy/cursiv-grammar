// The smoke test of the language: parse every file in example/, and check each
// tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "gml/CoreServices.hpp"
#include "gml/ast.hpp"

namespace {

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<gml::GmlCoreServices, gml::GmlSharedCoreServices,
                               gml::install_core_module>();
    cursiv::test::expectCleanParse(*audit_language.language.parser,
                                   "graph []\n");
  }

  const auto language =
      cursiv::createLanguage<gml::GmlCoreServices, gml::GmlSharedCoreServices,
                             gml::install_core_module>();

  {
    const std::string source = "graph [\rtext \"alpha\r beta\r gamma\"\r]\r";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* root = result.valueAs<gml::ast::List>();
    const auto* nested =
        root && root->entries.size() == 1
            ? std::get_if<gml::ast::List*>(&root->entries[0]->value)
            : nullptr;
    const auto* text =
        nested && (*nested)->entries.size() == 1
            ? std::get_if<std::string>(&(*nested)->entries[0]->value)
            : nullptr;

    REQUIRE(text);
    CHECK(*text == "alpha beta gamma");
    for (const auto source : {"graph [ value -NAN ]", "graph [ value +NAN ]"}) {
      const auto invalid =
          language.language.parser->parse(source, cursiv::kNoCancel);
      CHECK(!invalid.accepted || invalid.cst().recovered() ||
            !invalid.diagnostics.empty());
    }
  }

  const std::string source = R"GML(# graph data
graph [
  sample_value 1.E+12
  big 1234567890123456789012345678901234567890
  text "A &quot;x&quot; &amp; &#x1f680;"
  multiline "alpha
    beta
   gamma"
  infinity -INF
  invalidReference "&bogus;&#99999999999999999999999999;"
]
)GML";
  const auto parsed =
      cursiv::test::expectCleanParse(*language.language.parser, source, source);
  const auto* root = cursiv::ast_cast<gml::ast::List>(parsed.value);
  REQUIRE(root);

  REQUIRE(root->entries.size() == 1);
  const auto* const list = std::get<gml::ast::List*>(root->entries[0]->value);
  REQUIRE(list);
  REQUIRE(list->entries.size() == 6);
  CHECK(list->entries[0]->key == "sample_value");
  CHECK(std::get<gml::ast::Number*>(list->entries[0]->value)->literal ==
        "1.E+12");
  CHECK(std::get<gml::ast::Number*>(list->entries[1]->value)->literal ==
        "1234567890123456789012345678901234567890");
  CHECK(std::get<std::string>(list->entries[2]->value) == "A \"x\" & 🚀");
  REQUIRE(list->entries[2]->quoted);
  CHECK(std::get<std::string>(list->entries[3]->value) == "alpha beta gamma");
  CHECK(std::get<gml::ast::Number*>(list->entries[4]->value)->literal ==
        "-INF");
  CHECK(std::get<std::string>(list->entries[5]->value) ==
        "&bogus;&#99999999999999999999999999;");
  const std::string invalid = "graph [ 2bad 1 text bare ]";
  cursiv::test::expectCleanParse(*language.language.parser, invalid);

  const auto validation =
      cursiv::test::validationHelper(language.language, invalid);
  bool key = false, value = false;
  for (const auto& diagnostic : validation.diagnostics) {
    if (!diagnostic.code || !diagnostic.code->isString()) continue;
    key |= diagnostic.code->string() == "gml.key" &&
           diagnostic.range.begin == 8 && diagnostic.range.end == 12;
    value |= diagnostic.code->string() == "gml.value" &&
             diagnostic.range.begin == 20 && diagnostic.range.end == 24;
  }
  REQUIRE(key);
  REQUIRE(value);

  int total = 0;

  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".gml")
        continue;
      ++total;
      const std::filesystem::path path = entry.path();

      const std::string text = cursiv::test::readFile(path.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, path.filename().string());

      const auto* const root = result.valueAs<gml::ast::List>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("gml_grammar_test");
}
