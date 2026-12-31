#include "audit_regressions.hpp"
#include "native_regressions.hpp"
// The smoke test of the language: every file of example/ parses clean, and
// features.ttl is read back field by field so a converter that silently
// yields the wrong value (or refuses, visible only in `diagnostics`) is
// caught even though the structural checks alone would pass.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "turtle/CoreServices.hpp"
#include "turtle/ast.hpp"

namespace {

// features.ttl lives beside this test, not in the corpus: it is written here
// for the constructs the two upstream documents never reach.
const char* const kExamples[] = {
    CURSIV_EXAMPLE_DIR "/iriref_test.ttl", CURSIV_EXAMPLE_DIR "/Vehicle.ttl",
    CURSIV_EXAMPLE_DIR "/bot-0.3.1.ttl", CURSIV_TEST_DIR "/features.ttl"};

template <class T>
const T* as(const cursiv::AstNode* node) {
  return (node != nullptr && node->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(node)
             : nullptr;
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<turtle::TurtleCoreServices,
                                               turtle::TurtleSharedCoreServices,
                                               turtle::install_core_module>();

  for (const char* source :
       {"<urn:s> <urn:p> \"\xff\" .", "<urn:\xed\xa0\x80> <urn:p> <urn:o> .",
        "# \xff\n<urn:s> <urn:p> <urn:o> ."}) {
    const auto parsed =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
  {
    cursiv::test::expectCleanParse(
        *language.language.parser,
        "# café\n<urn:λ> <urn:p> \"\"\"emoji 😀\"\"\" .");
  }

  bool saw_features = false;

  for (const char* const name : kExamples) {
    const std::string text = cursiv::test::readFile(name);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, name);

    const turtle::ast::Document* doc = as<turtle::ast::Document>(result.value);
    REQUIRE(doc != nullptr);

    if (std::string_view(name).ends_with("features.ttl")) {
      // The parse result and its arena die with `result`: copy nothing,
      // read now.
      saw_features = true;

      REQUIRE(doc->statements.size() == 13);

      const auto* prefix = as<turtle::ast::PrefixDecl>(doc->statements[0]);
      REQUIRE(prefix != nullptr);
      CHECK(prefix->name == "ex:");
      CHECK(prefix->iri == "http://example.org/");

      const auto* sparqlPrefix =
          as<turtle::ast::SparqlPrefixDecl>(doc->statements[3]);
      REQUIRE(sparqlPrefix != nullptr);
      CHECK(sparqlPrefix->name == "foaf:");

      // `ex:Alice a foaf:Person ; ex:age 42 ; ex:balance -3.5 ; ...`
      const auto* alice = as<turtle::ast::Triples>(doc->statements[7]);
      REQUIRE(alice != nullptr);
      REQUIRE(alice->properties != nullptr);
      REQUIRE(alice->properties->items.size() == 9);

      const auto* isA =
          as<turtle::ast::RdfType>(alice->properties->items[0]->predicate);
      REQUIRE(isA != nullptr);

      const auto* age = alice->properties->items[1];
      const auto* ageValue = as<turtle::ast::NumberLit>(age->objects[0]);
      REQUIRE(ageValue != nullptr);
      CHECK(ageValue->text == "42");

      const auto* balance = alice->properties->items[2];
      const auto* balanceValue =
          as<turtle::ast::NumberLit>(balance->objects[0]);
      REQUIRE(balanceValue != nullptr);
      CHECK(balanceValue->text == "-3.5");

      const auto* name = alice->properties->items[5];
      const auto* nameValue = as<turtle::ast::RdfLiteral>(name->objects[0]);
      REQUIRE(nameValue != nullptr);
      CHECK(nameValue->value == "Alice");
      CHECK(nameValue->lang == "en");

      const auto* id = alice->properties->items[6];
      const auto* idValue = as<turtle::ast::RdfLiteral>(id->objects[0]);
      const auto* idType =
          idValue != nullptr ? as<turtle::ast::PrefixedTerm>(idValue->datatype)
                             : nullptr;
      REQUIRE(idValue != nullptr);
      CHECK(idValue->value == "007");
      REQUIRE(idType != nullptr);
      CHECK(idType->prefix.refText == "ex:");
      CHECK(idType->local == "Code");

      const auto* favorites = alice->properties->items[7];
      const auto* collection =
          as<turtle::ast::Collection>(favorites->objects[0]);
      REQUIRE(collection != nullptr);
      REQUIRE(collection->items.size() == 3);
    }
  }

  CHECK(saw_features);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  turtle_native_regressions::run();
  the_examples_parse();
  return cursiv::test::report("turtle_grammar_test");
}
