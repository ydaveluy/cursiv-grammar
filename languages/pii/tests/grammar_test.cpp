// The smoke test of the language: build the container the way a workspace
// does, parse every document under example/, and check the tree.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "pii/CoreServices.hpp"
#include "pii/ast.hpp"

namespace {

void the_examples_parse() {
  // The whole language in one call: the defaults, then `install_core_module`.
  const auto language =
      cursiv::createLanguage<pii::PiiCoreServices, pii::PiiSharedCoreServices,
                             pii::install_core_module>();

  int total = 0;

  struct Case {
    const char* source;
    const char* identifier;
    const char* year;
    const char* item;
    const char* check;
  };
  // Publisher XML examples exercise source forms the teaching grammar missed.
  for (const Case& test :
       {Case{"S0012365X15000898", "0012365X", "15", "00089", "8"},
        Case{"S0168-583X(16)91021-8", "0168583X", "16", "91021", "8"},
        Case{"S9999-9994(03)X7607-2", "99999994", "03", "X7607", "2"},
        Case{"S0092-8674(03)00309-X", "00928674", "03", "00309", "X"},
        Case{"B978-0-323-01679-7.10003-8", "9780323016797", "", "10003", "8"},
        Case{"B0-323-01679-0/10027-7", "0323016790", "", "10027", "7"},
        Case{"B0-8044-2957-X/00001-0", "080442957X", "", "00001", "0"}}) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, test.source, test.source);
    const auto* doc = result.valueAs<pii::ast::Doc>();

    REQUIRE(doc);
    REQUIRE(doc->id);
    CHECK(doc->item == test.item);
    CHECK(doc->check == test.check);
    CHECK(result.cst().text() == test.source);
    if (test.source[0] == 'S') {
      REQUIRE(doc->id->type == &cursiv::kAstTypeTag<pii::ast::Issn>);
      const auto& id = *static_cast<const pii::ast::Issn*>(doc->id);
      CHECK(id.digits == test.identifier && id.year == test.year);
    } else {
      CHECK(doc->id->type == &cursiv::kAstTypeTag<pii::ast::Isbn> &&
            static_cast<const pii::ast::Isbn*>(doc->id)->digits ==
                test.identifier);
    }
    CHECK(!doc->parent && doc->id->parent == doc && result.nodes().size() == 2);
  }
  for (const char* source :
       {"S001236AX15000898", "S0012365x15000898", "S99999994031X6072",
        "B978032301679X100038", "B0323016790/10027"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK((!result.accepted || result.cst().recovered() ||
           !result.diagnostics.empty()));
  }
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".pii")
        continue;
      const std::filesystem::path& file = entry.path();
      ++total;

      const std::string text = cursiv::test::readFile(file.string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, file.filename().string());

      const auto* const root = result.valueAs<pii::ast::Doc>();
      CHECK(root != nullptr);
    }
  }

  CHECK(total != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("pii_grammar_test");
}
