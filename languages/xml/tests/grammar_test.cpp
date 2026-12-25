#include "audit_regressions.hpp"
#include "dtd_island_cases.hpp"
// The smoke test of the language: every file under example/ and tests/
// parses clean and builds a Document whose root is an Element. The exit
// code is the verdict.

#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "xml/CoreServices.hpp"
#include "xml/ast.hpp"

namespace {

constexpr const char* kExamples[] = {
    "books.xml",         "declaration.xml", "underscore.xml",
    "unicode-names.xml", "web.xml",
};

// declaration.xml's own `<?xml ...?>` names three attributes: this is the
// one place a Declaration node's fields are read, not just its presence.
void check_declaration(const xml::ast::Document& doc) {
  REQUIRE(doc.declaration != nullptr);
  const std::vector<xml::ast::Attribute*>& attrs = doc.declaration->attributes;
  REQUIRE(attrs.size() == 3);
  CHECK(attrs[0]->name == "version" && attrs[0]->value == "1.0" &&
        attrs[1]->name == "encoding" && attrs[1]->value == "UTF-8" &&
        attrs[2]->name == "standalone" && attrs[2]->value == "yes");
}

// unicode-names.xml: element and attribute names outside ASCII -- U+66F8
// U+7C4D as the root, and an attribute name carrying the middle dot
// (U+00B7), which NameChar admits and NameStartChar does not.
void check_unicode_names(const xml::ast::Document& doc) {
  if (doc.root == nullptr) return;  // already failed above
  CHECK(doc.root->name == "書籍");
  CHECK(doc.root->attributes.size() == 2 &&
        doc.root->attributes[1]->name == "版·号");
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<xml::XmlCoreServices, xml::XmlSharedCoreServices,
                             xml::install_core_module>();
  xml_dtd_islands::run(*language.language.parser);
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());

  for (const char* name : kExamples) {
    const bool authored = std::string_view(name) == "declaration.xml" ||
                          std::string_view(name) == "unicode-names.xml";
    const std::string path =
        authored ? std::string(CURSIV_TEST_DIR) + "/" + name
                 : std::string(CURSIV_EXAMPLE_DIR) + "/example/" + name;

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<xml::ast::Document>();
    REQUIRE(root != nullptr);

    const auto& doc = *root;
    REQUIRE(doc.root != nullptr);

    if (std::string_view(name) == "declaration.xml") check_declaration(doc);
    if (std::string_view(name) == "unicode-names.xml") check_unicode_names(doc);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("xml_grammar_test");
}
