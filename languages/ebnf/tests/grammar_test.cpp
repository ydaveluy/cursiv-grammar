// The smoke test of the language: parse every file in example/, and check each
// one builds a clean Document.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "ebnf/CoreServices.hpp"
#include "ebnf/ast.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<ebnf::EbnfCoreServices,
                                               ebnf::EbnfSharedCoreServices,
                                               ebnf::install_core_module>();

  int parsed = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".ebnf")
        continue;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<ebnf::ast::Document>();
      REQUIRE(root != nullptr);

      const auto& document = *root;
      REQUIRE(!document.rules.empty());

      ++parsed;
    }
  }

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "<a>::=[{(x|<b>)}]|\n<b>::=y");
    const auto* doc = result.valueAs<ebnf::ast::Document>();

    REQUIRE(doc);
    REQUIRE(doc->rules.size() == 2);
    CHECK(doc->rules[0]->lhs->name == "a");
    REQUIRE(doc->rules[0]->alternatives.size() == 2);
    CHECK(doc->rules[0]->alternatives[1]->elements.empty());
    const auto* alt = doc->rules[0]->alternatives[0];
    const auto* opt =
        alt->elements.size() == 1
            ? cursiv::ast_cast<ebnf::ast::Optional>(alt->elements[0])
            : nullptr;
    const auto* repeated = opt && opt->alternatives.size() == 1 &&
                                   opt->alternatives[0]->elements.size() == 1
                               ? cursiv::ast_cast<ebnf::ast::ZeroOrMore>(
                                     opt->alternatives[0]->elements[0])
                               : nullptr;
    const auto* some = repeated && repeated->alternatives.size() == 1 &&
                               repeated->alternatives[0]->elements.size() == 1
                           ? cursiv::ast_cast<ebnf::ast::OneOrMore>(
                                 repeated->alternatives[0]->elements[0])
                           : nullptr;
    REQUIRE(some);
    REQUIRE(some->alternatives.size() == 2);
    REQUIRE(some->alternatives[0]->elements.size() == 1);
    REQUIRE(some->alternatives[1]->elements.size() == 1);
    const auto* literal =
        cursiv::ast_cast<ebnf::ast::Text>(some->alternatives[0]->elements[0]);
    const auto* reference =
        cursiv::ast_cast<ebnf::ast::Id>(some->alternatives[1]->elements[0]);
    REQUIRE(literal);
    CHECK(literal->value == "x");
    REQUIRE(reference);
    CHECK(reference->name == "b");
  }

  CHECK(parsed != 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("ebnf_grammar_test");
}
