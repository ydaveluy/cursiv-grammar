#include <filesystem>
#include <string>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "turtledoc/CoreServices.hpp"
#include "turtledoc/ast.hpp"

namespace {

template <class T>
const T* as(const cursiv::AstNode* node) {
  return (node != nullptr && node->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(node)
             : nullptr;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<turtledoc::TurtleDocCoreServices,
                             turtledoc::TurtleDocSharedCoreServices,
                             turtledoc::install_core_module>();
  for (const char* source :
       {"<urn:s> <urn:p> '\xff' .", "<urn:\xed\xa0\x80> <urn:p> <urn:o> .",
        "# \xff\n<urn:s> <urn:p> <urn:o> ."}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());

  const char* const kDocs[] = {CURSIV_TEST_DIR "/directives.ttl",
                               CURSIV_TEST_DIR "/features.ttl",
                               CURSIV_EXAMPLE_DIR "/bot-0.2.0.ttl"};
  bool saw_features = false;

  for (const char* const name : kDocs) {
    const std::string text = cursiv::test::readFile(name);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, name);

    const auto* doc = as<turtledoc::ast::Document>(result.value);
    REQUIRE(doc != nullptr);

    if (std::string_view(name).ends_with("features.ttl")) {
      // The parse result and its arena die with `result`: copy nothing,
      // read now.
      saw_features = true;

      REQUIRE(doc->statements.size() == 5);

      const auto* prefix = as<turtledoc::ast::PrefixDecl>(doc->statements[0]);
      REQUIRE(prefix != nullptr);
      CHECK(prefix->name == "ex:");
      CHECK(prefix->iri == "http://example.org/");

      const auto* sparqlPrefix =
          as<turtledoc::ast::SparqlPrefixDecl>(doc->statements[1]);
      REQUIRE(sparqlPrefix != nullptr);
      CHECK(sparqlPrefix->name == "foaf:");

      const auto* alice = as<turtledoc::ast::Triples>(doc->statements[2]);
      REQUIRE(alice != nullptr);
      REQUIRE(alice->properties != nullptr);
      REQUIRE(alice->properties->items.size() == 15);

      const auto* isA =
          as<turtledoc::ast::RdfType>(alice->properties->items[0]->predicate);
      REQUIRE(isA != nullptr);

      const auto* age = as<turtledoc::ast::NumberLit>(
          alice->properties->items[1]->objects[0]);
      REQUIRE(age != nullptr);
      CHECK(age->text == "42");

      const auto* balance = as<turtledoc::ast::NumberLit>(
          alice->properties->items[2]->objects[0]);
      REQUIRE(balance != nullptr);
      CHECK(balance->text == "-3.5");

      const auto* ratio = as<turtledoc::ast::NumberLit>(
          alice->properties->items[3]->objects[0]);
      REQUIRE(ratio != nullptr);
      CHECK(ratio->text == "1.e5");

      const auto* tiny = as<turtledoc::ast::NumberLit>(
          alice->properties->items[4]->objects[0]);
      REQUIRE(tiny != nullptr);
      CHECK(tiny->text == ".5e3");

      const auto* active =
          as<turtledoc::ast::BoolLit>(alice->properties->items[5]->objects[0]);
      REQUIRE(active != nullptr);
      CHECK(active->value == true);

      const auto* hidden =
          as<turtledoc::ast::BoolLit>(alice->properties->items[6]->objects[0]);
      REQUIRE(hidden != nullptr);
      CHECK(hidden->value == false);

      const auto* name = as<turtledoc::ast::RdfLiteral>(
          alice->properties->items[7]->objects[0]);
      REQUIRE(name != nullptr);
      CHECK(name->value == "Alice");
      CHECK(name->lang == "en");

      const auto* id = as<turtledoc::ast::RdfLiteral>(
          alice->properties->items[8]->objects[0]);
      const auto* idType = id != nullptr
                               ? as<turtledoc::ast::PrefixedTerm>(id->datatype)
                               : nullptr;
      REQUIRE(id != nullptr);
      CHECK(id->value == "007");
      REQUIRE(idType != nullptr);
      CHECK(idType->prefix.refText == "ex:");
      CHECK(idType->local == "Code");

      const auto* friendNode = as<turtledoc::ast::BlankNode>(
          alice->properties->items[9]->objects[0]);
      REQUIRE(friendNode != nullptr);
      CHECK(friendNode->label == "b1");

      const auto* favorites = as<turtledoc::ast::Collection>(
          alice->properties->items[10]->objects[0]);
      REQUIRE(favorites != nullptr);
      REQUIRE(favorites->items.size() == 3);

      const auto* extra = as<turtledoc::ast::BlankNodePropertyList>(
          alice->properties->items[11]->objects[0]);
      REQUIRE(extra != nullptr);
      REQUIRE(extra->properties != nullptr);
      REQUIRE(extra->properties->items.size() == 1);

      const auto* tag = as<turtledoc::ast::PrefixedTerm>(
          alice->properties->items[12]->objects[0]);
      REQUIRE(tag != nullptr);
      CHECK(tag->local == "x\\~y");

      const auto* note = as<turtledoc::ast::RdfLiteral>(
          alice->properties->items[13]->objects[0]);
      REQUIRE(note != nullptr);
      CHECK(note->value == "it''s here");

      const auto* quote = as<turtledoc::ast::RdfLiteral>(
          alice->properties->items[14]->objects[0]);
      REQUIRE(quote != nullptr);
      CHECK(quote->value == "she said \"\"hi\"\" to me");

      const auto* knowsAnon = as<turtledoc::ast::Triples>(doc->statements[3]);
      REQUIRE(knowsAnon != nullptr);
      REQUIRE(knowsAnon->properties != nullptr);
      REQUIRE(knowsAnon->properties->items.size() == 1);
      const auto* anon = as<turtledoc::ast::BlankNode>(
          knowsAnon->properties->items[0]->objects[0]);
      REQUIRE(anon != nullptr);
      CHECK(anon->label.empty());
    }
  }

  REQUIRE(saw_features);

  // Turtle comments may follow a completed statement.
  {
    cursiv::test::expectCleanParse(*language.language.parser,
                                   "ex:s ex:p ex:o . # nope\n");
  }

  // StringLiteralQuote excludes CR/LF: an unterminated short string does not
  // absorb the next line.
  {
    const cursiv::ParseResult result = language.language.parser->parse(
        "ex:s ex:p \"unterminated .\nex:s ex:p \"ok\" .\n", cursiv::kNoCancel);
    CHECK(result.cst().recovered());
  }

  // Invalid scalar escapes retain the editable AST and precise diagnostics.
  struct EscapeCase {
    const char *source, *escape;
  };
  for (const auto& c :
       {EscapeCase{R"(<urn:s> <urn:p> "\uD800" .)", R"(\uD800)"},
        {R"(<urn:\U00110000> <urn:p> <urn:o> .)", R"(\U00110000)"},
        {R"(<urn:s> <urn:p> ([<urn:q> "\UFFFFFFFF"]) .)", R"(\UFFFFFFFF)"},
        {R"(PREFIX ex: <urn:\uDFFF> ex:s ex:p ex:o .)", R"(\uDFFF)"}}) {
    cursiv::test::expectCleanParse(*language.language.parser, c.source,
                                   c.source);
    const auto validation =
        cursiv::test::validationHelper(language.language, c.source);

    REQUIRE(validation.diagnostics.size() == 1);
    const auto& d = validation.diagnostics[0];
    REQUIRE(d.code);
    REQUIRE(d.code->isString());
    CHECK(d.code->string() == "turtledoc.unicode-scalar");
    CHECK(std::string_view(c.source).substr(
              d.range.begin, d.range.end - d.range.begin) == c.escape);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("turtledoc_grammar_test");
}
