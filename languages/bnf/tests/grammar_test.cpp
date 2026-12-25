// The smoke test of the language: build the container the way a workspace
// does, read every sample, and check the tree.

#include <string>
#include <utility>

#include "bnf/CoreServices.hpp"
#include "bnf/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

struct Sample {
  const char* dir;
  const char* name;
};

constexpr Sample kSamples[] = {
    {CURSIV_EXAMPLE_DIR, "treutwein-algol60.bnf"},
    {CURSIV_EXAMPLE_DIR, "wiki-bnf.bnf"},
    {CURSIV_EXAMPLE_DIR, "unicode-ebnf.bnf"},
    {CURSIV_EXAMPLE_DIR, "ebnf.bnf"},
    {CURSIV_EXAMPLE_DIR, "postal.bnf"},
    {CURSIV_EXAMPLE_DIR, "letter1.bnf"},
    {CURSIV_EXAMPLE_DIR, "shutup.bnf"},
    {CURSIV_EXAMPLE_DIR, "parens.bnf"},
    {CURSIV_EXAMPLE_DIR, "pemdas.bnf"},
    {CURSIV_EXAMPLE_DIR, "exp.bnf"},
    {CURSIV_TEST_DIR, "arrow-forms.bnf"},
};

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<bnf::BnfCoreServices, bnf::BnfSharedCoreServices,
                             bnf::install_core_module>();

  for (const Sample& sample : kSamples) {
    const std::string path = std::string(sample.dir) + "/" + sample.name;

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<bnf::ast::Grammar>();
    CHECK(root != nullptr);
  }

  for (const auto& [text, count] :
       {std::pair{"x ::=", 1u}, std::pair{"x ::= | \"a\"", 2u},
        std::pair{"x ::= \"a\" |", 2u}, std::pair{"x ::= ||", 3u},
        std::pair{"<x> ::= | <x> |", 3u}}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* grammar = cursiv::ast_cast<bnf::ast::Grammar>(result.value);

    REQUIRE(grammar);
    REQUIRE(grammar->productions.size() == 1);
    CHECK(grammar->productions[0]->name == "x");
    REQUIRE(grammar->productions[0]->alternatives.size() == count);
    CHECK(count != 3 ||
          grammar->productions[0]->alternatives[0]->elements.empty());
  }
  for (const char* text :
       {"<head> ::= one <mid> ::= two", "head ::= one mid ::= two"}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* grammar = cursiv::ast_cast<bnf::ast::Grammar>(result.value);

    REQUIRE(grammar);
    REQUIRE(grammar->productions.size() == 1);
    REQUIRE(grammar->productions[0]->alternatives.size() == 1);
    const auto& elements = grammar->productions[0]->alternatives[0]->elements;
    REQUIRE(elements.size() == 4);
    REQUIRE(elements[1]->nonterminal);
    CHECK(elements[1]->text == "mid");
    REQUIRE(!elements[2]->nonterminal);
    CHECK(elements[2]->text == "::=");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "<less|greater> --> < | >\nnext-->ok");
    const auto* grammar = cursiv::ast_cast<bnf::ast::Grammar>(result.value);

    REQUIRE(grammar);
    REQUIRE(grammar->productions.size() == 2);
    CHECK(grammar->productions[0]->name == "less|greater");
    REQUIRE(grammar->productions[0]->alternatives.size() == 2);
    CHECK(grammar->productions[1]->name == "next");
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "x ::=\nother ::= \"\"\nnext ::= <x> | \"a\"");
    const auto* grammar = cursiv::ast_cast<bnf::ast::Grammar>(result.value);

    REQUIRE(grammar);
    REQUIRE(grammar->productions.size() == 3);
    CHECK(grammar->productions[0]->alternatives[0]->elements.empty());
    REQUIRE(grammar->productions[1]->alternatives[0]->elements.size() == 1);
    CHECK(grammar->productions[1]->alternatives[0]->elements[0]->text.empty());
    REQUIRE(
        !grammar->productions[1]->alternatives[0]->elements[0]->nonterminal);
    REQUIRE(grammar->productions[2]->alternatives[0]->elements.size() == 1);
    CHECK(grammar->productions[2]->alternatives[0]->elements[0]->nonterminal);
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "<a> ::= <b|c>\n  <d> e |\n<f|g> ::= <h>\n| \"i\"\n<|j> ::=\nkk ::= l");
    const auto* grammar = cursiv::ast_cast<bnf::ast::Grammar>(result.value);

    REQUIRE(grammar);
    std::string read;
    for (const auto* production : grammar->productions) {
      read.append(production->name).append(" =");
      for (const auto* alternative : production->alternatives) {
        for (const auto* element : alternative->elements)
          read.append(element->nonterminal ? " @" : " ").append(element->text);
        read += " /";
      }
      read += '\n';
    }
    CHECK(read ==
          "a = < b / c > @d e / /\n"
          "f|g = @h / i /\n"
          "|j = /\n"
          "kk = l /\n");
    // An empty alternative ends its production before the new line.
    CHECK(result.cst()[grammar->productions[2]->cstNodeId].end == 52);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("bnf_grammar_test");
}
