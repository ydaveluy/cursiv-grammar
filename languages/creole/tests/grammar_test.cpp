// The smoke test of the language: every file under example/ parses clean (no
// recovery) and builds a Document at its root.

#include <string>
#include <utility>
#include <vector>

#include "creole/CoreServices.hpp"
#include "creole/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

constexpr const char* kExamples[] = {
    "bold.creole",     "italics.creole",          "linebreaks.creole",
    "links.creole",    "recursive.creole",        "titles.creole",
    "complete.creole", "lists-and-tables.creole", "garden_wiki.creole",
};

void the_examples_parse() {
  const auto language = cursiv::createLanguage<creole::CreoleCoreServices,
                                               creole::CreoleSharedCoreServices,
                                               creole::install_core_module>();

  for (const auto text : {"a\n----\n", "a\r\n  ---- \r\n", "a\n----"}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    const auto* doc = result.valueAs<creole::ast::Document>();

    REQUIRE(doc);
    REQUIRE(doc->blocks.size() == 2);
    REQUIRE(cursiv::ast_cast<creole::ast::Paragraph>(doc->blocks[0]));
    CHECK(cursiv::ast_cast<creole::ast::Hline>(doc->blocks[1]));
  }
  // The next line goes on with the text of a paragraph or an item, or opens a
  // block.
  for (const auto& [text, expected] :
       {std::pair{"a\nb\n\nc", "p<a><\n><b>p<c>"},
        std::pair{"a\n= b\nc\n  * d\ne\n** f\n## g\n|h\n",
                  "p<a>=p<c>*<d><\n><e>*<f>#<g>|"},
        std::pair{"a\n=b\nc\n----\n", "p<a>=p<c>-"},
        std::pair{"a\n## b\n =\n", "p<a><\n><## b><\n>< =>"},
        std::pair{"a\n** b", "p<a><\n><>"},
        std::pair{"* a\n----\n* b\n=\n = c", "*<a>-*<b><\n><=>="},
        std::pair{"a\n{{{b}}}\n{{{\nc\n}}}", "p<a><\n><>{"},
        std::pair{"# a\n \nb\n", "#<a>p<b>"}}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text, text);
    std::string blocks;
    for (const auto* block : result.valueAs<creole::ast::Document>()->blocks) {
      const std::vector<creole::ast::Markup*>* content = nullptr;
      if (const auto* p = cursiv::ast_cast<creole::ast::Paragraph>(block)) {
        blocks += 'p';
        content = &p->content;
      } else if (const auto* b =
                     cursiv::ast_cast<creole::ast::BulletItem>(block)) {
        blocks += '*';
        content = &b->content;
      } else if (const auto* n =
                     cursiv::ast_cast<creole::ast::NumberedItem>(block)) {
        blocks += '#';
        content = &n->content;
      } else
        blocks += cursiv::ast_cast<creole::ast::Title>(block)      ? '='
                  : cursiv::ast_cast<creole::ast::TableRow>(block) ? '|'
                  : cursiv::ast_cast<creole::ast::Hline>(block)    ? '-'
                                                                   : '{';
      if (!content) continue;
      for (const auto* item : *content) {
        const auto* run = cursiv::ast_cast<creole::ast::Text>(item);
        blocks += '<' + std::string(run ? run->text : "") + '>';
      }
    }
    CHECK(blocks == expected);
  }
  for (const char* const name : kExamples) {
    const bool authored = std::string(name) == "lists-and-tables.creole";
    const std::string path = authored
                                 ? std::string(CURSIV_TEST_DIR) + "/" + name
                                 : std::string(CURSIV_EXAMPLE_DIR) + "/" + name;

    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<creole::ast::Document>();
    CHECK(root != nullptr);
  }

  for (const std::string source :
       {"{{{\n}}}", "{{{ \t\r\n}}} \t\r\n", "{{{ \t\n}}}"}) {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, source, source);
    const auto* doc = cursiv::ast_cast<creole::ast::Document>(result.value);
    const auto* block =
        doc && doc->blocks.size() == 1
            ? cursiv::ast_cast<creole::ast::Preformatted>(doc->blocks[0])
            : nullptr;

    REQUIRE(block);
    CHECK(block->text.empty());
  }
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, "{{{\n}}}suffix\n }}}\nfinal\n}}}");
    const auto* doc = cursiv::ast_cast<creole::ast::Document>(result.value);
    const auto* block =
        doc && doc->blocks.size() == 1
            ? cursiv::ast_cast<creole::ast::Preformatted>(doc->blocks[0])
            : nullptr;

    REQUIRE(block);
    CHECK(block->text == "}}}suffix\n }}}\nfinal");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("creole_grammar_test");
}
