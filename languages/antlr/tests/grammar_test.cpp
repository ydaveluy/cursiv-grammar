#include <filesystem>
#include <string>

#include "antlr/CoreServices.hpp"
#include "antlr/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "modern_cases.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<antlr::AntlrCoreServices,
                                               antlr::AntlrSharedCoreServices,
                                               antlr::install_core_module>();
  {
    constexpr auto text = R"(lexer grammar T;
@members { void f() { const char* x = "}"; /* } */ } }
A : 'a' { f({1}); };
mode M;
B : 'b';
)";
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* grammar = result.valueAs<antlr::ast::Grammar>();
    REQUIRE(grammar);
    REQUIRE(grammar->modes.size() == 1);
    REQUIRE(grammar->actions.size() == 1);
    CHECK(grammar->actions[0]->text ==
          " void f() { const char* x = \"}\"; /* } */ } ");
    bool action = false;
    for (const auto* node : result.nodes()) {
      if (const auto* value = cursiv::ast_cast<antlr::ast::Action>(node))
        action |= value->text == " f({1}); ";
    }
    CHECK(action);
  }

  antlr_audit::modern_cases(language);

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "lexer grammar T; @members { int n = 6 /**// 2; } "
        "options { caseInsensitive=true; } A: 'a';");
    const auto* grammar = result.valueAs<antlr::ast::Grammar>();

    REQUIRE(grammar);
    REQUIRE(grammar->actions.size() == 1);
    REQUIRE(grammar->options.size() == 1);
    CHECK(grammar->actions[0]->text == " int n = 6 /**// 2; ");
    CHECK(grammar->options[0]->name == "caseInsensitive");
  }

  // A line comment reads any bytes, UTF-8 or not, up to a line end. In an
  // action it hides the braces and the quotes.
  for (const std::string comment : {"//", "// r:b; } \u8868\u793a \u2028",
                                    "//\xE2\x80 \xFF\xC3", "// it's } \""})
    for (const std::string end : {"\n", "\r", "\r\n"}) {
      const std::string text = "grammar T;" + comment + end + "r:{" + comment +
                               end + "x};" + comment;
      const auto result =
          cursiv::test::expectCleanParse(*language.language.parser, text, text);
      std::string hidden, action;
      for (cursiv::NodeId id = 0; id < result.cst().size(); ++id)
        if (result.cst()[id].isHidden()) hidden += result.cst().text(id);
      for (const auto* node : result.nodes())
        if (const auto* value = cursiv::ast_cast<antlr::ast::Action>(node))
          action += value->text;
      CHECK(hidden == comment + comment);
      CHECK(action == comment + end + "x");
    }

  // The official ANTLR 4.13.2 tool accepts tokens {} but requires a name
  // in channels {}. Neither block accepts a trailing comma.
  for (const char* text :
       {"lexer grammar T; channels {} A:'a';", "grammar T; tokens { A, } r:A;",
        "lexer grammar T; channels { C, } A:'a';"}) {
    const auto result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "grammar T; tokens {} r:'x';");
  }

  const std::filesystem::path dir = CURSIV_EXAMPLE_DIR;
  int checked = 0;
  for (const auto& entry : std::filesystem::directory_iterator(dir)) {
    if (entry.path().extension() != ".g4") continue;
    ++checked;
    const std::string text = cursiv::test::readFile(entry.path().string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const auto* const root = result.valueAs<antlr::ast::Grammar>();
    CHECK(root != nullptr);
  }
  REQUIRE(checked != 0);

  // Field values read back out of one document, not just its shape: a
  // converter that silently mis-parses would still leave the structural
  // checks above green.
  const std::string parserText =
      cursiv::test::readFile((dir / "ANTLRv4Parser.g4").string());
  const cursiv::ParseResult parserResult =
      language.language.parser->parse(parserText, cursiv::kNoCancel);
  const auto& parserGrammar =
      *static_cast<const antlr::ast::Grammar*>(parserResult.value);
  CHECK(parserGrammar.name == "ANTLRv4Parser");
  REQUIRE(parserGrammar.parserOnly);
  REQUIRE(!parserGrammar.lexerOnly);
  REQUIRE(parserGrammar.options.size() == 1);
  CHECK(parserGrammar.options[0]->name == "tokenVocab");
  CHECK(parserGrammar.options[0]->vocab.refText == "ANTLRv4Lexer");

  bool foundGrammarSpec = false;
  for (const antlr::ast::RuleDecl* const rule : parserGrammar.rules) {
    if (rule->type != &cursiv::kAstTypeTag<antlr::ast::ParserRule>) continue;
    const auto* const pr = static_cast<const antlr::ast::ParserRule*>(rule);
    if (pr->name != "grammarSpec") continue;
    foundGrammarSpec = true;
    REQUIRE(pr->alternatives.size() == 1);
    CHECK(pr->alternatives[0]->elements.size() == 5);
  }
  CHECK(foundGrammarSpec);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("antlr_grammar_test");
}
