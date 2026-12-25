// The smoke test of the language: every example parses clean, and a few
// real field values come back out of one document's AST -- a converter that
// silently yields the wrong value would still pass a structural check alone.

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "powerbuilderdw/CoreServices.hpp"
#include "powerbuilderdw/ast.hpp"

namespace {

using Language = decltype(cursiv::createLanguage<
                          powerbuilderdw::PowerbuilderdwCoreServices,
                          powerbuilderdw::PowerbuilderdwSharedCoreServices,
                          powerbuilderdw::install_core_module>());

// Parses `text` (kept alive by the caller for as long as the result is
// read) and checks the common shape every sample must have.
const powerbuilderdw::ast::Document* parse_clean(Language& language,
                                                 const std::string& text,
                                                 const char* label,
                                                 cursiv::ParseResult& out) {
  out = cursiv::test::expectCleanParse(*language.language.parser, text, label);
  return out.valueAs<powerbuilderdw::ast::Document>();
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<powerbuilderdw::PowerbuilderdwCoreServices,
                             powerbuilderdw::PowerbuilderdwSharedCoreServices,
                             powerbuilderdw::install_core_module>();

  for (const std::string_view number : {"1e999", "1e-999"}) {
    const std::string source = "DATAWINDOW(UNITS=" + std::string(number) + ")";
    const auto result =
        cursiv::test::validationHelper(language.language, source);
    CHECK(!result.diagnostics.empty());
  }

  const char* const samples[] = {
      CURSIV_EXAMPLE_DIR "/d_example_detail_events.srd",
      CURSIV_TEST_DIR "/header_and_types.srd",
      CURSIV_TEST_DIR "/values.srd",
  };

  // Every text stays alive for the whole function: every string_view in
  // every tree points into one of these buffers.
  std::string texts[3];
  cursiv::ParseResult results[3];

  for (int i = 0; i < 3; ++i) {
    texts[i] = cursiv::test::readFile(samples[i]);
    REQUIRE(!texts[i].empty());
    REQUIRE(parse_clean(const_cast<Language&>(language), texts[i], samples[i],
                        results[i]) != nullptr);
  }

  // header_and_types.srd: the header, the release clause, TABLE(...)'s two
  // attribute shapes, a nested attribute list, and the RETRIEVE/ARGUMENTS
  // escape handling.
  const auto& doc =
      *static_cast<const powerbuilderdw::ast::Document*>(results[1].value);
  REQUIRE(doc.headerLines.size() == 2);
  REQUIRE(doc.release.has_value());
  CHECK(*doc.release == 12.0);
  REQUIRE(doc.properties.size() == 4);

  const auto* const table =
      static_cast<const powerbuilderdw::ast::TableProperty*>(doc.properties[1]);
  REQUIRE(table->type ==
          &cursiv::kAstTypeTag<powerbuilderdw::ast::TableProperty>);
  REQUIRE(table->items.size() == 5);

  const auto* const col0 =
      static_cast<const powerbuilderdw::ast::ColumnTypeAttr*>(table->items[0]);
  REQUIRE(col0->type ==
          &cursiv::kAstTypeTag<powerbuilderdw::ast::ColumnTypeAttr>);
  CHECK(col0->dataType == "CHAR");
  REQUIRE(col0->size);
  REQUIRE(*col0->size == 30.0);

  const auto* const col1 =
      static_cast<const powerbuilderdw::ast::ColumnTypeAttr*>(table->items[1]);
  bool sawFilter = false;
  for (const powerbuilderdw::ast::Attr* const attr : col1->attrs) {
    if (attr->type != &cursiv::kAstTypeTag<powerbuilderdw::ast::NestedAttr>)
      continue;
    const auto* const nested =
        static_cast<const powerbuilderdw::ast::NestedAttr*>(attr);
    if (nested->key == "FILTER" && nested->items.size() == 2) sawFilter = true;
  }
  REQUIRE(sawFilter);

  const auto* const retrieve =
      static_cast<const powerbuilderdw::ast::RetrieveAttr*>(table->items[2]);
  REQUIRE(retrieve->type ==
          &cursiv::kAstTypeTag<powerbuilderdw::ast::RetrieveAttr>);
  REQUIRE(retrieve->retrieveText.find("\"X\"") != std::string_view::npos);
  const auto* args = cursiv::ast_cast<powerbuilderdw::ast::RetrievalArguments>(
      table->items[3]);
  REQUIRE(args);
  REQUIRE(args->items.size() == 2);
  CHECK(args->items[0]->name == "ID");
  CHECK(args->items[0]->type == "INTEGER");
  CHECK(args->items[1]->name == "NAME");

  {
    const std::string source =
        cursiv::test::readFile(CURSIV_TEST_DIR "/vendor-external.srd");
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const auto* p = r.valueAs<powerbuilderdw::ast::Document>();

    REQUIRE(p);
    REQUIRE(p->headerLines.size() == 1);
    REQUIRE(p->release);
    CHECK(*p->release == 19);
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "$PBExportHeader$d_test.srd\n"
        "datawindow(units=0) table(arguments = ((\"arg_name\", string "
        "list),(\"id\", number)) "
        "column=(type=decimal(10) name=id) retrieve=\"select id\" "
        "update=\"t\") "
        "data(9007199254740993,12345678901234.5678901234,-1,) text(text='~~' "
        "name=next) ");
    const auto* p = r.valueAs<powerbuilderdw::ast::Document>();
    const auto* table =
        p && p->properties.size() == 4
            ? cursiv::ast_cast<powerbuilderdw::ast::TableProperty>(
                  p->properties[1])
            : nullptr;
    const auto* data =
        p && p->properties.size() == 4
            ? cursiv::ast_cast<powerbuilderdw::ast::AttrProperty>(
                  p->properties[2])
            : nullptr;
    const auto* text =
        p && p->properties.size() == 4
            ? cursiv::ast_cast<powerbuilderdw::ast::AttrProperty>(
                  p->properties[3])
            : nullptr;
    const auto* args =
        table && table->items.size() == 4
            ? cursiv::ast_cast<powerbuilderdw::ast::RetrievalArguments>(
                  table->items[0])
            : nullptr;

    REQUIRE(args);
    REQUIRE(args->items.size() == 2);
    CHECK(args->items[0]->name == "arg_name");
    REQUIRE(args->items[0]->list);
    CHECK(args->items[1]->type == "number");
    REQUIRE(data);
    REQUIRE(data->attrs.size() == 3);
    REQUIRE(text);
    REQUIRE(text->attrs.size() == 2);
    const auto* attribute =
        cursiv::ast_cast<powerbuilderdw::ast::SimpleAttr>(text->attrs[0]);
    const auto* value =
        attribute ? std::get_if<std::string>(&attribute->value) : nullptr;
    REQUIRE(value);
    CHECK(*value == "~");
    const char* numbers[] = {"9007199254740993", "12345678901234.5678901234",
                             "-1"};
    for (std::size_t i = 0; i < 3; ++i) {
      const auto* a =
          cursiv::ast_cast<powerbuilderdw::ast::LiteralAttr>(data->attrs[i]);
      const auto* n =
          a ? std::get_if<powerbuilderdw::ast::NumberValue*>(&a->value)
            : nullptr;
      REQUIRE(n);
      REQUIRE(*n);
      CHECK((*n)->text == numbers[i]);
    }
  }
  // A key may hold a list of attributes, a list of values or one value.
  {
    namespace ast = powerbuilderdw::ast;
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "text(a.b=(c=1, d=(\"s\")) e=((string),({,date)) f = g[1 to 2, 3])");
    const auto* p = r.valueAs<ast::Document>();
    const auto* text =
        p && p->properties.size() == 1
            ? cursiv::ast_cast<ast::AttrProperty>(p->properties[0])
            : nullptr;
    REQUIRE(text);
    REQUIRE(text->attrs.size() == 3);

    const auto* list = cursiv::ast_cast<ast::NestedAttr>(text->attrs[0]);
    REQUIRE(list);
    CHECK(list->key == "a.b");
    REQUIRE(list->items.size() == 2);
    const auto* first = cursiv::ast_cast<ast::SimpleAttr>(list->items[0]);
    REQUIRE(first);
    CHECK(first->key == "c");
    const auto* inner = cursiv::ast_cast<ast::NestedAttr>(list->items[1]);
    REQUIRE(inner);
    CHECK(inner->key == "d");
    REQUIRE(inner->items.size() == 1);
    CHECK(cursiv::ast_cast<ast::LiteralAttr>(inner->items[0]) != nullptr);

    const auto* values = cursiv::ast_cast<ast::SimpleAttr>(text->attrs[1]);
    REQUIRE(values);
    CHECK(values->key == "e");
    const auto* groups = std::get_if<ast::NestedValue*>(&values->value);
    REQUIRE(groups);
    REQUIRE(*groups);
    REQUIRE((*groups)->groups.size() == 2);
    CHECK((*groups)->groups[1]->items.size() == 2);

    const auto* array = cursiv::ast_cast<ast::SimpleAttr>(text->attrs[2]);
    REQUIRE(array);
    CHECK(array->key == "f");
    REQUIRE(array->array);
    CHECK(array->array->bounds.size() == 2);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("powerbuilderdw_grammar_test");
}
