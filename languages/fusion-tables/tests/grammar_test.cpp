// The grammar's smoke test: every document under tests/ and the example parse
// clean, and real field values read back -- a converter that silently gave the
// wrong value would still pass a structural-only check.

#include <iterator>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "fusiontables/CoreServices.hpp"
#include "fusiontables/ast.hpp"

namespace {

namespace ast = fusiontables::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<fusiontables::FusionTablesCoreServices,
                             fusiontables::FusionTablesSharedCoreServices,
                             fusiontables::install_core_module>();
  const cursiv::Parser& parser = *language.language.parser;

  {
    const std::string source =
        "INSERT INTO T (X) VALUES (" + std::string(400, '9') + ");";
    const auto overflow = parser.parse(source, cursiv::kNoCancel);
    CHECK(!overflow.diagnostics.empty());
  }

  const char* const docs[] = {
      CURSIV_TEST_DIR "/select.fql",
      CURSIV_TEST_DIR "/ddl.fql",
      CURSIV_TEST_DIR "/dml.fql",
      CURSIV_EXAMPLE_DIR "/city-atlas.fql",
  };
  std::string texts[std::size(docs)];
  for (std::size_t i = 0; i < std::size(docs); ++i)
    texts[i] = cursiv::test::readFile(docs[i]);

  cursiv::ParseResult results[std::size(docs)];
  for (std::size_t i = 0; i < std::size(docs); ++i) {
    REQUIRE(!texts[i].empty());
    results[i] = cursiv::test::expectCleanParse(parser, texts[i], docs[i]);
  }

  // select.fql
  {
    const auto* doc = as<ast::Document>(results[0].value);
    REQUIRE(doc != nullptr);
    REQUIRE(doc->statements.size() == 12);

    const auto* s0 = as<ast::SelectStmt>(doc->statements[0]);
    REQUIRE(s0 != nullptr);
    REQUIRE(s0->items.size() == 1);
    REQUIRE(s0->items[0]->star);
    REQUIRE(s0->from != nullptr);
    CHECK(s0->from->name == "Cities");

    const auto* s1 = as<ast::SelectStmt>(doc->statements[1]);
    REQUIRE(s1 != nullptr);
    REQUIRE(s1->items.size() == 3);
    REQUIRE(s1->items[0]->column != nullptr);
    CHECK(s1->items[0]->column->table == "Cities");
    CHECK(s1->items[0]->column->column == "Name");
    CHECK(s1->items[1]->tableStar == "Cities");
    REQUIRE(s1->items[2]->aggregate != nullptr);
    CHECK(s1->items[2]->aggregate->func == ast::AggregateFunc::Count);
    CHECK(s1->items[2]->aggregate->column->column == "Population");
    CHECK(s1->from->name == "Cities");
    CHECK(s1->from->alias == "c");
    REQUIRE(s1->joins.size() == 1);
    CHECK(s1->joins[0]->table->name == "Countries");
    CHECK(s1->joins[0]->left->column == "CountryId");
    CHECK(s1->joins[0]->right->table == "Countries");
    const auto* where1 = as<ast::BinaryExpr>(s1->where);
    REQUIRE(where1 != nullptr);
    CHECK(where1->op == ast::LogicalOp::And);
    REQUIRE(as<ast::CompareCond>(where1->left) != nullptr);
    CHECK(as<ast::CompareCond>(where1->left)->op == ast::CompareOp::Greater);
    REQUIRE(as<ast::TextCond>(where1->right) != nullptr);
    CHECK(as<ast::TextCond>(where1->right)->op == ast::TextOp::Like);
    REQUIRE(s1->groupBy.size() == 2);
    CHECK(s1->groupBy[1]->column == "CountryId");
    REQUIRE(s1->orderBy.size() == 2);
    REQUIRE(s1->orderBy[0]->distanceFrom != nullptr);
    CHECK(s1->orderBy[0]->distanceFrom->lat == 37.7);
    CHECK(s1->orderBy[0]->distanceFrom->lng == -122.4);
    REQUIRE(s1->orderBy[0]->descending);
    REQUIRE(s1->orderBy[1]->distanceFrom == nullptr);
    REQUIRE(!s1->orderBy[1]->descending);
    REQUIRE(s1->offset.has_value());
    CHECK(*s1->offset == 10.0);
    REQUIRE(s1->limit.has_value());
    CHECK(*s1->limit == 20.0);

    const auto* s2 = as<ast::SelectStmt>(doc->statements[2]);
    const auto* where2 = as<ast::BinaryExpr>(s2->where);
    REQUIRE(where2 != nullptr);
    CHECK(where2->op == ast::LogicalOp::Or);
    REQUIRE(as<ast::IntersectsCond>(where2->left) != nullptr);
    REQUIRE(as<ast::IntersectsCond>(where2->right) != nullptr);
    const auto* circle =
        as<ast::Circle>(as<ast::IntersectsCond>(where2->left)->shape);
    REQUIRE(circle != nullptr);
    CHECK(circle->radius == 5.0);
    const auto* rect =
        as<ast::Rectangle>(as<ast::IntersectsCond>(where2->right)->shape);
    REQUIRE(rect != nullptr);
    CHECK(rect->corner2->lat == 10.0);

    const auto* s3 = as<ast::SelectStmt>(doc->statements[3]);
    const auto* in3 = as<ast::InCond>(s3->where);
    REQUIRE(in3 != nullptr);
    REQUIRE(in3->values.size() == 3);
    CHECK(in3->values[2]->value == "east");

    const auto* s4 = as<ast::SelectStmt>(doc->statements[4]);
    const auto* between4 = as<ast::BetweenCond>(s4->where);
    REQUIRE(between4 != nullptr);
    CHECK(as<ast::NumberLit>(between4->low)->value == 1.0);
    CHECK(as<ast::NumberLit>(between4->high)->value == 100.0);

    constexpr ast::TextOp kOps[] = {
        ast::TextOp::StartsWith,
        ast::TextOp::EndsWith,
        ast::TextOp::ContainsIgnoringCase,
        ast::TextOp::DoesNotContain,
        ast::TextOp::NotEqualTo,
        ast::TextOp::Matches,
        ast::TextOp::Like,
    };
    for (std::size_t i = 0; i < std::size(kOps); ++i) {
      const auto* s = as<ast::SelectStmt>(doc->statements[5 + i]);
      const auto* cond = s == nullptr ? nullptr : as<ast::TextCond>(s->where);
      REQUIRE(cond != nullptr);
      CHECK(cond->op == kOps[i]);
    }
  }

  // ddl.fql
  {
    const auto* doc = as<ast::Document>(results[1].value);
    REQUIRE(doc != nullptr);
    REQUIRE(doc->statements.size() == 6);

    const auto* alter = as<ast::AlterTableStmt>(doc->statements[0]);
    REQUIRE(alter != nullptr);
    CHECK(alter->table == "OldCities");
    CHECK(alter->newName == "Cities");

    const auto* view = as<ast::CreateViewStmt>(doc->statements[1]);
    REQUIRE(view != nullptr);
    CHECK(view->name == "BigCities");
    REQUIRE(view->items.size() == 2);
    CHECK(view->from->name == "Cities");
    REQUIRE(as<ast::CompareCond>(view->where) != nullptr);
    REQUIRE(view->joins.size() == 1);
    CHECK(view->joins[0]->table->name == "Countries");

    const auto* cta = as<ast::CreateTableAsSelectStmt>(doc->statements[2]);
    REQUIRE(cta != nullptr);
    CHECK(cta->name == "Snapshot");
    CHECK(cta->from == "Cities");

    const auto* drop = as<ast::DropTableStmt>(doc->statements[3]);
    REQUIRE(drop != nullptr);
    CHECK(drop->table == "OldSnapshot");

    const auto* describe = as<ast::DescribeStmt>(doc->statements[4]);
    REQUIRE(describe != nullptr);
    CHECK(describe->table == "Cities");

    CHECK(as<ast::ShowTablesStmt>(doc->statements[5]) != nullptr);
  }

  // dml.fql
  {
    const auto* doc = as<ast::Document>(results[2].value);
    REQUIRE(doc != nullptr);
    REQUIRE(doc->statements.size() == 7);

    const auto* ins0 = as<ast::InsertStmt>(doc->statements[0]);
    REQUIRE(ins0 != nullptr);
    CHECK(ins0->table == "Cities");
    REQUIRE(ins0->columns.size() == 3);
    CHECK(ins0->columns[1] == "Population");
    REQUIRE(ins0->values.size() == 3);
    CHECK(as<ast::StringLit>(ins0->values[0])->value == "San Francisco");
    CHECK(as<ast::NumberLit>(ins0->values[1])->value == 883305.0);

    const auto* upd = as<ast::UpdateStmt>(doc->statements[1]);
    REQUIRE(upd != nullptr);
    CHECK(upd->table == "Cities");
    REQUIRE(upd->assignments.size() == 2);
    CHECK(upd->assignments[0]->column == "Population");
    CHECK(as<ast::NumberLit>(upd->assignments[0]->value)->value == 883305.0);
    CHECK(upd->assignments[1]->column == "Region");
    CHECK(as<ast::StringLit>(upd->assignments[1]->value)->value == "west");
    CHECK(upd->whereColumn == "Name");
    CHECK(upd->whereValue->value == "San Francisco");

    const auto* del2 = as<ast::DeleteStmt>(doc->statements[2]);
    REQUIRE(del2 != nullptr);
    CHECK(del2->whereColumn == "Name");
    CHECK(as<ast::StringLit>(del2->whereValue)->value == "Obsolete City");

    const auto* del3 = as<ast::DeleteStmt>(doc->statements[3]);
    REQUIRE(del3 != nullptr);
    CHECK(del3->whereColumn == "Population");
    REQUIRE(as<ast::NumberLit>(del3->whereValue) != nullptr);
    CHECK(as<ast::NumberLit>(del3->whereValue)->value == 100.0);

    const auto* del4 = as<ast::DeleteStmt>(doc->statements[4]);
    REQUIRE(del4 != nullptr);
    CHECK(del4->table == "TempTable");
    CHECK(del4->whereColumn.empty());
    REQUIRE(del4->whereValue == nullptr);

    const auto* ins5 = as<ast::InsertStmt>(doc->statements[5]);
    REQUIRE(ins5 != nullptr);
    CHECK(as<ast::StringLit>(ins5->values[0])->value == "O'Fallon");

    const auto* ins6 = as<ast::InsertStmt>(doc->statements[6]);
    REQUIRE(ins6 != nullptr);
    CHECK(ins6->table == "my-table");
    CHECK(ins6->columns[0] == "col-a");
    CHECK(ins6->columns[1] == "col-b");
    CHECK(as<ast::NumberLit>(ins6->values[0])->value == -3.5);
    CHECK(as<ast::NumberLit>(ins6->values[1])->value == 42.0);
  }

  // A statement missing its result column list must not parse clean.
  {
    const cursiv::ParseResult result =
        parser.parse("SELECT FROM Cities;", cursiv::kNoCancel);
    CHECK(result.cst().recovered() || !result.diagnostics.empty());
  }

  // A block comment never closed runs to the end of the text, as the
  // reference's `('*/' | EOF)` reads it.
  {
    cursiv::test::expectCleanParse(parser,
                                   "SELECT * FROM Cities; /* unterminated");
  }

  // OFFSET and LIMIT are written on their own or in that order.
  {
    const auto result = cursiv::test::expectCleanParse(
        parser,
        "SELECT * FROM Cities LIMIT 10; SELECT * FROM Cities OFFSET 5;");
    const auto* doc = as<ast::Document>(result.value);
    REQUIRE(doc != nullptr);
    REQUIRE(doc->statements.size() == 2);
    const auto* limited = as<ast::SelectStmt>(doc->statements[0]);
    const auto* skipped = as<ast::SelectStmt>(doc->statements[1]);
    REQUIRE(limited != nullptr && skipped != nullptr);
    CHECK(!limited->offset && limited->limit == 10.0);
    CHECK(skipped->offset == 5.0 && !skipped->limit);
    CHECK(
        !parser
             .parse("SELECT * FROM Cities LIMIT 1 OFFSET 1;", cursiv::kNoCancel)
             .diagnostics.empty());
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("fusiontables_grammar_test");
}
