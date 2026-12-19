// The smoke test of the language: every file under example/ parses clean (no
// recovery) and builds a Document at its root.

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "creole/CoreServices.hpp"
#include "creole/ast.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

constexpr const char* kExamples[] = {
    "bold.creole",     "italics.creole",          "linebreaks.creole",
    "links.creole",    "recursive.creole",        "titles.creole",
    "complete.creole", "lists-and-tables.creole",
};

int fail(const char* file, const char* what) {
  std::fprintf(stderr, "creole: %s: %s\n", file, what);
  return 1;
}

}  // namespace

int main() {
  const auto language = cursiv::createLanguage<creole::CreoleCoreServices,
                                               creole::CreoleSharedCoreServices,
                                               creole::install_core_module>();

  for (const auto text : {"a\n----\n", "a\r\n  ---- \r\n", "a\n----"}) {
    const auto result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto* doc = result.valueAs<creole::ast::Document>();
    if (!result.accepted || !result.diagnostics.empty() || !doc ||
        doc->blocks.size() != 2 ||
        !cursiv::ast_cast<creole::ast::Paragraph>(doc->blocks[0]) ||
        !cursiv::ast_cast<creole::ast::Hline>(doc->blocks[1]))
      return fail("horizontal-rule",
                  "expected a paragraph followed by a horizontal rule");
  }
  for (const char* const name : kExamples) {
    const bool authored = std::string(name) == "lists-and-tables.creole";
    const std::string path = authored
                                 ? std::string(CURSIV_TEST_DIR) + "/" + name
                                 : std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    std::ifstream file(path);
    if (!file) return fail(name, "the sample document is not readable");
    const std::string text((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());

    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    if (result.cst().recovered())
      return fail(name, "the sample does not parse");
    if (!result.diagnostics.empty())
      return fail(name, "the sample carries a diagnostic");

    const cursiv::AstNode* const root = result.value;
    if (root == nullptr ||
        root->type != &cursiv::kAstTypeTag<creole::ast::Document>)
      return fail(name, "the parse built no document");
  }

  for (const std::string source :
       {"{{{\n}}}", "{{{ \t\r\n}}} \t\r\n", "{{{ \t\n}}}"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    const auto* doc = cursiv::ast_cast<creole::ast::Document>(result.value);
    const auto* block =
        doc && doc->blocks.size() == 1
            ? cursiv::ast_cast<creole::ast::Preformatted>(doc->blocks[0])
            : nullptr;
    if (!result.accepted || result.cst().recovered() ||
        !result.diagnostics.empty() || !block || !block->text.empty())
      return fail("native-empty-block", "empty nowiki block was lost");
  }
  {
    const auto result = language.language.parser->parse(
        "{{{\n}}}suffix\n }}}\nfinal\n}}}", cursiv::kNoCancel);
    const auto* doc = cursiv::ast_cast<creole::ast::Document>(result.value);
    const auto* block =
        doc && doc->blocks.size() == 1
            ? cursiv::ast_cast<creole::ast::Preformatted>(doc->blocks[0])
            : nullptr;
    if (!result.accepted || result.cst().recovered() ||
        !result.diagnostics.empty() || !block ||
        block->text != "}}}suffix\n }}}\nfinal")
      return fail("native-block-close", "a partial closer truncated the block");
  }

  std::puts("creole: every sample parses");
  return 0;
}
