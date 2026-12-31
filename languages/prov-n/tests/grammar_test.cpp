// The smoke test of the language: every corpus document parses clean, and
// one is read back field by field to catch a converter that silently
// mismaps its value.

#include <filesystem>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "provn/CoreServices.hpp"
#include "provn/ast.hpp"

namespace {

const char* const kExamples[] = {
    "example1.provn", "example2.provn", "example3.provn",
    "example4.provn", "loan2.provn",    "pc1-full.provn",
};

void the_examples_parse() {
  const auto language = cursiv::createLanguage<provn::ProvNCoreServices,
                                               provn::ProvNSharedCoreServices,
                                               provn::install_core_module>();
  // Inputs found by fuzzing that once broke the parser.
  for (const auto& file :
       std::filesystem::directory_iterator(CURSIV_TEST_DIR "/fuzz"))
    cursiv::test::expectValidTree(*language.language.parser,
                                  cursiv::test::readFile(file.path().string()),
                                  file.path().filename().string());

  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser, R"prov(document
prefix ex <http://example.org/\u00E9>
entity(𐀀, [ex:big=1234567890123456789012345678901234567890,
            ex:text="line\n\u00E9\U0001F600",
            ex:long="""long\ttext"""])
activity(ex:a, 2026-10-28T12:00:00+14:00, -)
endDocument)prov");
    const auto* doc = result.valueAs<provn::ast::Document>();

    REQUIRE(doc);
    REQUIRE(doc->prefixes.size() == 1);
    CHECK(doc->prefixes[0]->iri == "http://example.org/é");
    REQUIRE(doc->expressions.size() == 2);
    const auto* e =
        cursiv::ast_cast<provn::ast::EntityExpr>(doc->expressions[0]);
    REQUIRE(e);
    CHECK(e->entity->local == "𐀀");
    REQUIRE(e->attributes.size() == 3);
    const auto* integer =
        cursiv::ast_cast<provn::ast::IntLiteral>(e->attributes[0]->value);
    const auto* text =
        cursiv::ast_cast<provn::ast::StringLiteral>(e->attributes[1]->value);
    const auto* longText =
        cursiv::ast_cast<provn::ast::StringLiteral>(e->attributes[2]->value);
    REQUIRE(integer);
    CHECK(integer->value == "1234567890123456789012345678901234567890");
    REQUIRE(text);
    CHECK(text->text == "line\né😀");
    REQUIRE(longText);
    CHECK(longText->text == "long\ttext");
  }
  for (const auto* source :
       {"document activity(a,2026-10-28T12:00:00+19:00,-) endDocument",
        "document activity(a,2026-10-28T12:00:00+14:01,-) endDocument",
        "document entity(\ue000) endDocument",
        "document activity(a,2026-02-29T12:00:00,-) endDocument",
        "document activity(a,1900-02-29T12:00:00,-) endDocument"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  for (const auto* source :
       {"document activity(a,2000-02-29T24:00:00,-) endDocument",
        "document activity(a,0000-02-29T00:00:00,-) endDocument",
        "document activity(a,-0004-02-29T00:00:00,-) endDocument",
        // A local part may start like a comment.
        "document entity(ex://a, [p=\"1\"%%ex://t]) endDocument"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<provn::ast::Document>();
    REQUIRE(root != nullptr);

    const auto& doc = *root;
    CHECK(!doc.expressions.empty());
  }

  // features.provn covers constructs the corpus never uses: wasStartedBy,
  // wasEndedBy, wasInvalidatedBy, wasInformedBy, wasInfluencedBy, hadMember,
  // a typed literal, an extensibility relation with every argument shape,
  // and a bundle.
  {
    const std::string text = cursiv::test::readFile(CURSIV_FEATURES_SAMPLE);
    REQUIRE(!text.empty());
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto* const root = result.valueAs<provn::ast::Document>();
    REQUIRE(root != nullptr);
    const auto& doc = *root;
    REQUIRE(doc.bundles.size() == 1);
    CHECK(doc.bundles[0]->expressions.size() == 2);
  }

  // example4.provn, read back field by field: a default namespace, a
  // bare identifier and a prefixed one both reaching EntityExpr.
  const std::string ex4Text = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/example4.provn");
  const cursiv::ParseResult ex4Result =
      language.language.parser->parse(ex4Text, cursiv::kNoCancel);
  const auto& ex4 = *static_cast<const provn::ast::Document*>(ex4Result.value);

  REQUIRE(ex4.defaultNamespace.has_value());
  CHECK(*ex4.defaultNamespace == "http://anotherexample.org/");
  REQUIRE(ex4.prefixes.size() == 1);
  CHECK(ex4.prefixes[0]->name == "ex:");
  REQUIRE(ex4.expressions.size() == 4);

  REQUIRE(ex4.expressions[0]->type ==
          &cursiv::kAstTypeTag<provn::ast::EntityExpr>);
  const auto& entity0 =
      *static_cast<const provn::ast::EntityExpr*>(ex4.expressions[0]);
  CHECK(entity0.entity->local == "e2");

  REQUIRE(ex4.expressions[2]->type ==
          &cursiv::kAstTypeTag<provn::ast::EntityExpr>);
  const auto& entity2 =
      *static_cast<const provn::ast::EntityExpr*>(ex4.expressions[2]);
  CHECK(entity2.entity->prefix.refText == "ex:");
  CHECK(entity2.entity->local == "e2");

  // example1.provn: the typed attribute value on the second entity.
  const std::string ex1Text = cursiv::test::readFile(
      std::string(CURSIV_EXAMPLE_DIR) + "/example1.provn");
  const cursiv::ParseResult ex1Result =
      language.language.parser->parse(ex1Text, cursiv::kNoCancel);
  const auto& ex1 = *static_cast<const provn::ast::Document*>(ex1Result.value);
  REQUIRE(ex1.expressions.size() == 5);
  const auto& entityWithAttrs =
      *static_cast<const provn::ast::EntityExpr*>(ex1.expressions[3]);
  REQUIRE(entityWithAttrs.attributes.size() == 2);
  REQUIRE(entityWithAttrs.attributes[0]->value->type ==
          &cursiv::kAstTypeTag<provn::ast::StringLiteral>);
  const auto& labelValue = *static_cast<const provn::ast::StringLiteral*>(
      entityWithAttrs.attributes[0]->value);
  CHECK(labelValue.text == "employment-stats-2011");
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("provn_grammar_test");
}
