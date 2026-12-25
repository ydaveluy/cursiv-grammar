#include "audit_regressions.hpp"
#include "unicode_source_regressions.hpp"
// The smoke test of the language: every corpus document parses clean, this
// port's own documents cover what the corpus never exercises, and one is
// read back field by field to catch a converter that silently mismaps its
// value.

#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "sparql/CoreServices.hpp"
#include "sparql/ast.hpp"

namespace {

const char* const kExamples[] = {
    "caseInsensitiveIdentifiers.rq",
    "catalogue_export.rq",
    "example1.rq",
    "example2.rq",
    "example3.rq",
    "example4.rq",
    "example5.rq",
};

const char* const kOwnDocs[] = {
    "select_features.rq", "reduced_star_from.rq", "construct_features.rq",
    "describe_star.rq",   "describe_all.rq",      "ask_features.rq",
};

void the_examples_parse() {
  const auto language = cursiv::createLanguage<sparql::SparqlCoreServices,
                                               sparql::SparqlSharedCoreServices,
                                               sparql::install_core_module>();
  sparql_uchar_tests::run(language.language);

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<sparql::ast::Query>();
    CHECK(root != nullptr);
  }

  for (const char* const name : kOwnDocs) {
    const std::string path = std::string(CURSIV_TEST_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<sparql::ast::Query>();
    CHECK(root != nullptr);
  }

  // select_features.rq, read back field by field: BASE/PREFIX, the SELECT
  // form's flags, the group pattern's five element kinds, a blank node
  // property list, a collection, a long-string escape (the STRING_LITERAL_
  // LONG2 fix) and a datatype/langtag literal.
  {
    const std::string path =
        std::string(CURSIV_TEST_DIR) + "/select_features.rq";
    const std::string text = cursiv::test::readFile(path);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto& query = *static_cast<const sparql::ast::Query*>(result.value);
    REQUIRE(query.prologue != nullptr);
    REQUIRE(query.prologue->base != nullptr);
    CHECK(query.prologue->base->value == "http://example.org/base/");
    REQUIRE(query.prologue->prefixes.size() == 2);

    const auto* const select =
        std::get_if<sparql::ast::SelectQuery*>(&query.form);
    REQUIRE(select != nullptr);
    REQUIRE(*select != nullptr);
    const sparql::ast::SelectQuery& sel = **select;
    REQUIRE(sel.distinct);
    REQUIRE(sel.vars.size() == 2);
    REQUIRE(sel.vars[1]->type == &cursiv::kAstTypeTag<sparql::ast::Var>);
    CHECK(static_cast<const sparql::ast::Var*>(sel.vars[1])->name == "y");

    REQUIRE(sel.where != nullptr);
    bool sawOptional = false, sawUnion = false, sawGraph = false;
    int filterCount = 0, tripleCount = 0;
    for (const auto& element : sel.where->elements) {
      if (std::get_if<sparql::ast::OptionalGraphPattern*>(&element))
        sawOptional = true;
      else if (std::get_if<sparql::ast::GroupOrUnionGraphPattern*>(&element))
        sawUnion = true;
      else if (std::get_if<sparql::ast::GraphGraphPattern*>(&element))
        sawGraph = true;
      else if (std::get_if<sparql::ast::Filter*>(&element))
        ++filterCount;
      else if (std::get_if<sparql::ast::Triple*>(&element))
        ++tripleCount;
    }
    REQUIRE(sawOptional);
    REQUIRE(sawUnion);
    REQUIRE(sawGraph);
    CHECK(filterCount == 5);
    CHECK(tripleCount == 9);

    // The bio field: a raw '\'' and a decoded '\\' -- the two string
    // defects this port fixes.
    bool sawBio = false, sawBlank = false, sawCollection = false;
    for (const auto& element : sel.where->elements) {
      const auto* const tripleP = std::get_if<sparql::ast::Triple*>(&element);
      if (tripleP == nullptr || *tripleP == nullptr) continue;
      const auto* const props = (*tripleP)->properties;
      if (props == nullptr) continue;
      for (const auto* const po : props->items) {
        if (po == nullptr) continue;
        for (const auto* const obj : po->objects) {
          if (obj == nullptr) continue;
          if (obj->type == &cursiv::kAstTypeTag<sparql::ast::StringLit>) {
            const auto& s = *static_cast<const sparql::ast::StringLit*>(obj);
            if (s.value.find('\'') != std::string_view::npos &&
                s.value.find('\\') != std::string_view::npos)
              sawBio = true;
          } else if (obj->type ==
                     &cursiv::kAstTypeTag<sparql::ast::BlankNodePropertyList>) {
            sawBlank = true;
            const auto& bnode =
                *static_cast<const sparql::ast::BlankNodePropertyList*>(obj);
            if (bnode.properties != nullptr)
              for (const auto* const nestedPo : bnode.properties->items) {
                if (nestedPo == nullptr) continue;
                for (const auto* const nestedObj : nestedPo->objects) {
                  if (nestedObj != nullptr &&
                      nestedObj->type ==
                          &cursiv::kAstTypeTag<sparql::ast::Collection>)
                    sawCollection = true;
                }
              }
          } else if (obj->type ==
                     &cursiv::kAstTypeTag<sparql::ast::Collection>) {
            sawCollection = true;
          }
        }
      }
    }
    REQUIRE(sawBio);
    REQUIRE(sawBlank);
    CHECK(sawCollection);
  }

  // reduced_star_from.rq: REDUCED, star, two dataset clauses (one NAMED).
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/reduced_star_from.rq");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& query = *static_cast<const sparql::ast::Query*>(result.value);
    const auto* const select =
        std::get_if<sparql::ast::SelectQuery*>(&query.form);
    REQUIRE(select != nullptr);
    REQUIRE(*select != nullptr);
    const sparql::ast::SelectQuery& sel = **select;
    REQUIRE(sel.reduced);
    REQUIRE(sel.star);
    REQUIRE(sel.datasets.size() == 2);
    REQUIRE(sel.datasets[1]->named);
    REQUIRE(sel.modifier->limit.has_value());
    CHECK(*sel.modifier->limit == "5");
    REQUIRE(sel.modifier->offset.has_value());
    CHECK(*sel.modifier->offset == "1");
  }

  // construct_features.rq: the template holds one triple.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/construct_features.rq");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& query = *static_cast<const sparql::ast::Query*>(result.value);
    const auto* const construct =
        std::get_if<sparql::ast::ConstructQuery*>(&query.form);
    REQUIRE(construct != nullptr);
    REQUIRE(*construct != nullptr);
    CHECK((*construct)->templateTriples.size() == 1);
  }

  // ask_features.rq: an AskQuery, no solution modifier to read.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/ask_features.rq");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& query = *static_cast<const sparql::ast::Query*>(result.value);
    CHECK(std::holds_alternative<sparql::ast::AskQuery*>(query.form));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regressions::run();
  the_examples_parse();
  return cursiv::test::report("sparql_grammar_test");
}
