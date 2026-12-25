
#include "cql3/CoreServices.hpp"
#include "cql3/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
// The grammar end to end: every document under `example/` parses clean --
// no recovery, no diagnostics -- and builds a Root at the top. One document
// (createTable.cql3) is also read back field by field, since a structural
// pass alone would not catch a converter that silently returns the wrong
// value.

#include <filesystem>
#include <string>

#include "cursiv/syntax-tree/AstNode.hpp"
#include "json_insert.hpp"
#include "terms_selectors.hpp"

namespace {

namespace fs = std::filesystem;

void check_create_table(const auto& language, const fs::path& dir) {
  const fs::path path = dir / "example" / "createTable.cql3";
  const std::string text = cursiv::test::readFile(path.string());
  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, path.filename().string());

  const auto* const root = result.valueAs<cql3::ast::Root>();
  REQUIRE(root != nullptr);
  const auto& doc = *root;
  REQUIRE(doc.statements.size() == 1);

  const cql3::ast::Statement* const stmt = doc.statements[0];
  REQUIRE(stmt != nullptr);
  REQUIRE(stmt->type == &cursiv::kAstTypeTag<cql3::ast::CreateTable>);
  const auto& table = *static_cast<const cql3::ast::CreateTable*>(stmt);

  CHECK(table.keyspace == "cycling");
  CHECK(table.table == "race_winners");
  REQUIRE(table.columns.size() == 3);
  CHECK(table.columns[0]->name == "race_name");
  CHECK(table.columns[0]->type->name == "text");
  CHECK(table.columns[2]->name == "cyclist_name");
  CHECK(table.columns[2]->type->name == "FROZEN");
  REQUIRE(table.columns[2]->type->params.size() == 1);
  CHECK(table.columns[2]->type->params[0]->name == "fullname");
  REQUIRE(table.primaryKey != nullptr);
  REQUIRE(table.primaryKey->partitionColumns.size() == 1);
  CHECK(table.primaryKey->partitionColumns[0] == "race_name");
  REQUIRE(table.primaryKey->clusteringColumns.size() == 1);
  CHECK(table.primaryKey->clusteringColumns[0] == "race_position");
}

template <class T>
const T* is(const cursiv::AstNode* node) {
  return node != nullptr && node->type == &cursiv::kAstTypeTag<T>
             ? static_cast<const T*>(node)
             : nullptr;
}

// `{}` is a set literal wherever a collection is expected (Cassandra's
// Parser.g forces the empty braces to a set); a map needs one pair.
void check_empty_braces(const auto& language) {
  const fs::path path = "{}";
  const std::string text =
      "UPDATE t SET a = {} WHERE id = 1;\n"
      "INSERT INTO t (id, c) VALUES (1, {});\n"
      "UPDATE t SET b = {1: 2} WHERE id = 1;\n";
  const cursiv::ParseResult result =
      cursiv::test::expectCleanParse(*language.language.parser, text);

  const auto* const root = is<cql3::ast::Root>(result.value);
  REQUIRE(root != nullptr);
  REQUIRE(root->statements.size() == 3);
  const auto* const set_update = is<cql3::ast::Update>(root->statements[0]);
  const auto* const insert = is<cql3::ast::Insert>(root->statements[1]);
  const auto* const map_update = is<cql3::ast::Update>(root->statements[2]);
  REQUIRE(set_update != nullptr);
  REQUIRE(set_update->assignments.size() == 1);
  REQUIRE(is<cql3::ast::SetLit>(set_update->assignments[0]->value) != nullptr);
  REQUIRE(insert != nullptr);
  REQUIRE(insert->values.size() == 2);
  REQUIRE(is<cql3::ast::SetLit>(insert->values[1]) != nullptr);
  REQUIRE(map_update != nullptr);
  REQUIRE(map_update->assignments.size() == 1);
  CHECK(is<cql3::ast::MapLit>(map_update->assignments[0]->value) != nullptr);
}

// A handful of constructs the upstream corpus never exercises (BEGIN BATCH,
// CREATE TRIGGER, IF NOT EXISTS, ALLOW FILTERING, NORECURSIVE, CONTAINS[
// KEY], a hex literal, SUPERUSER/NOSUPERUSER, ROLE ... OPTIONS, a
// materialized view's trailing `AND` relations, INITCOND's hash and
// nested-list shapes) -- authored here, under tests/, per the corpus rule:
// example/ holds only the upstream corpus.
void check_coverage(const auto& language, const fs::path& dir) {
  const fs::path path = fs::path(dir) / "coverage.cql3";
  const std::string text = cursiv::test::readFile(path.string());
  const cursiv::ParseResult result = cursiv::test::expectCleanParse(
      *language.language.parser, text, path.filename().string());

  CHECK(result.value->type == &cursiv::kAstTypeTag<cql3::ast::Root>);
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<cql3::Cql3CoreServices,
                                               cql3::Cql3SharedCoreServices,
                                               cql3::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "CREATE TABLE \"a\"\"b\" (k int PRIMARY KEY, x "
        "list<frozen<list<int>>>, v vector<float,3>);\nINSERT INTO t (k,s,n,d) "
        "VALUES "
        "(:key,'a\\b',123456789012345678901234567890,-12345678901234567890."
        "123456789e-10);\nUPDATE users SET favs['author'] = ? WHERE id = "
        ":id;\nSELECT * FROM t WHERE k = ? LIMIT :n;");

    const auto* doc = r.valueAs<cql3::ast::Root>();
    REQUIRE(doc);
    REQUIRE(doc->statements.size() == 4);
    const auto* table =
        cursiv::ast_cast<cql3::ast::CreateTable>(doc->statements[0]);
    REQUIRE(table);
    CHECK(table->table == "a\"b");
    REQUIRE(table->columns.size() == 3);
    REQUIRE(table->columns[1]->type->params.size() == 1);
    CHECK(table->columns[1]->type->params[0]->name == "frozen");
    CHECK(table->columns[1]->type->params[0]->params[0]->params[0]->name ==
          "int");
    CHECK(table->columns[2]->type->params[1]->name == "3");
    const auto* ins = cursiv::ast_cast<cql3::ast::Insert>(doc->statements[1]);
    REQUIRE(ins);
    REQUIRE(ins->values.size() == 4);
    const auto* key = cursiv::ast_cast<cql3::ast::BindMarker>(ins->values[0]);
    const auto* str = cursiv::ast_cast<cql3::ast::StringLit>(ins->values[1]);
    const auto* integer = cursiv::ast_cast<cql3::ast::IntLit>(ins->values[2]);
    const auto* dec = cursiv::ast_cast<cql3::ast::FloatLit>(ins->values[3]);
    REQUIRE(key);
    CHECK(key->name == "key");
    REQUIRE(str);
    CHECK(str->value == "a\\b");
    REQUIRE(integer);
    CHECK(integer->value == "123456789012345678901234567890");
    REQUIRE(dec);
    CHECK(dec->value == "-12345678901234567890.123456789e-10");
    const auto* update =
        cursiv::ast_cast<cql3::ast::Update>(doc->statements[2]);
    REQUIRE(update);
    REQUIRE(update->assignments.size() == 1);
    const auto* index =
        cursiv::ast_cast<cql3::ast::StringLit>(update->assignments[0]->index);
    REQUIRE(index);
    REQUIRE(index->value == "author");
    REQUIRE(
        cursiv::ast_cast<cql3::ast::BindMarker>(update->assignments[0]->value));
    const auto* select =
        cursiv::ast_cast<cql3::ast::Select>(doc->statements[3]);
    REQUIRE(select);
    CHECK(cursiv::ast_cast<cql3::ast::BindMarker>(select->limit));
  }
  {
    auto doc = language.shared->documentFactory->fromString(
        "CREATE TABLE t (k int PRIMARY KEY, v vector<float,0>);",
        "file:///audit.cql3", cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "--without a space\nCREATE TABLE MixedCase (A int, B int, PRIMARY KEY "
        "((A,B))) WITH cdc=true;"
        "INSERT INTO t (k,u,f,d,b) VALUES (1,{Field: 'x'},-Infinity,1h30m,0x);"
        "SELECT * FROM t WHERE k IN :keys AND labels['x'] != 'y' "
        "GROUP BY a,b ORDER BY a DESC,b ASC PER PARTITION LIMIT ? LIMIT 10;"
        "CREATE TRIGGER tr ON ks.tbl USING 'example.Trigger';"
        "CREATE AGGREGATE agg(int,text) SFUNC state STYPE int;"
        "UPDATE t SET a=[1]+a,b=b+[2],c=c+? WHERE k=1;"
        "SELECT Ks.Fn(a) FROM t; --final");

    const auto* doc = r.valueAs<cql3::ast::Root>();
    REQUIRE(doc);
    REQUIRE(doc->statements.size() == 7);
    const auto* table =
        cursiv::ast_cast<cql3::ast::CreateTable>(doc->statements[0]);
    const auto* insert =
        cursiv::ast_cast<cql3::ast::Insert>(doc->statements[1]);
    const auto* select =
        cursiv::ast_cast<cql3::ast::Select>(doc->statements[2]);
    const auto* trigger =
        cursiv::ast_cast<cql3::ast::CreateTrigger>(doc->statements[3]);
    const auto* aggregate =
        cursiv::ast_cast<cql3::ast::CreateAggregate>(doc->statements[4]);
    const auto* update =
        cursiv::ast_cast<cql3::ast::Update>(doc->statements[5]);
    const auto* call_select =
        cursiv::ast_cast<cql3::ast::Select>(doc->statements[6]);
    REQUIRE(table);
    CHECK(table->table == "mixedcase");
    REQUIRE(table->primaryKey);
    REQUIRE(table->primaryKey->partitionColumns.size() == 2);
    CHECK(table->primaryKey->clusteringColumns.empty());
    REQUIRE(insert);
    REQUIRE(insert->values.size() == 5);
    REQUIRE(select);
    REQUIRE(select->groupBy.size() == 2);
    REQUIRE(select->orderBy.size() == 2);
    REQUIRE(select->orderBy[0]->descending);
    REQUIRE(*select->orderBy[0]->descending);
    REQUIRE(select->orderBy[1]->descending);
    REQUIRE(!*select->orderBy[1]->descending);
    REQUIRE(cursiv::ast_cast<cql3::ast::BindMarker>(select->perPartitionLimit));
    REQUIRE(select->where.size() == 2);
    REQUIRE(trigger);
    CHECK(trigger->onKeyspace == "ks");
    CHECK(trigger->onTable == "tbl");
    REQUIRE(aggregate);
    REQUIRE(aggregate->argTypes.size() == 2);
    CHECK(aggregate->finalfunc.empty());
    REQUIRE(!aggregate->initcond);
    REQUIRE(update);
    REQUIRE(update->assignments.size() == 3);
    REQUIRE(update->assignments[0]->counterOp);
    REQUIRE(update->assignments[0]->counterOp->deltaFirst);
    REQUIRE(update->assignments[1]->counterOp);
    REQUIRE(!update->assignments[1]->counterOp->deltaFirst);
    REQUIRE(update->assignments[2]->counterOp);
    REQUIRE(cursiv::ast_cast<cql3::ast::BindMarker>(
        update->assignments[2]->counterOp->deltaOperand));
    REQUIRE(call_select);
    REQUIRE(call_select->elements.size() == 1);
    REQUIRE(call_select->elements[0]->call);
    CHECK(call_select->elements[0]->call->keyspace == "ks");
    CHECK(call_select->elements[0]->call->name == "fn");
    const auto* udt = cursiv::ast_cast<cql3::ast::UdtLit>(insert->values[1]);
    const auto* duration =
        cursiv::ast_cast<cql3::ast::DurationLit>(insert->values[3]);
    const auto* in = cursiv::ast_cast<cql3::ast::InRelation>(select->where[0]);
    const auto* compare =
        cursiv::ast_cast<cql3::ast::CompareRelation>(select->where[1]);
    REQUIRE(udt);
    REQUIRE(udt->fields.size() == 1);
    CHECK(udt->fields[0]->field == "field");
    REQUIRE(duration);
    CHECK(duration->value == "1h30m");
    REQUIRE(in);
    REQUIRE(in->marker);
    CHECK(in->marker->name == "keys");
    REQUIRE(compare);
    REQUIRE(compare->index);
    CHECK(compare->op == cql3::ast::CompareOp::neq);
  }
  for (const std::string source :
       {"CREATE AGGREGATE empty() SFUNC state STYPE int INITCOND 0;",
        "INSERT INTO t (d) VALUES (P1Y2M3DT4H5M6S);",
        "INSERT INTO t (d) VALUES (-P0001-02-03T04:05:06);",
        "INSERT INTO t (f) VALUES (NaN);", "SELECT JSON DISTINCT k FROM t;",
        "CREATE CUSTOM INDEX i ON t (a,VALUES(b)) USING 'example.Index' WITH "
        "OPTIONS={};"}) {
    cursiv::test::expectCleanParse(*language.language.parser, source, source);
  }
  {
    auto document = language.shared->documentFactory->fromString(
        "CREATE TYPE \"list\" (x int); CREATE TABLE t (k int PRIMARY KEY, "
        "v frozen<\"list\">);",
        "file:///quoted-type.cql3", cursiv::kNoCancel);
    REQUIRE(document->parseResult.accepted);
    REQUIRE(!document->parseResult.cst().recovered());
    CHECK(document->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *document, cursiv::kNoCancel);
    const auto* root = document->parseResult.valueAs<cql3::ast::Root>();
    const auto* table =
        root && root->statements.size() == 2
            ? cursiv::ast_cast<cql3::ast::CreateTable>(root->statements[1])
            : nullptr;
    CHECK(diagnostics.empty());
    REQUIRE(table);
    REQUIRE(table->columns.size() == 2);
    REQUIRE(table->columns[1]->type->params.size() == 1);
    CHECK(table->columns[1]->type->params[0]->quoted);
  }
  {
    // Unreserved keywords are column names, and a quoted name keeps its case.
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "UPDATE t SET count = count + 1, ttl = ttl - 2, uuid = [1] + uuid, "
        "\"Count\" = \"Count\" + 1 WHERE count = 1 AND writetime = 2;"
        "SELECT \"Count\", \"Fn\"(uuid), COUNT(a) FROM t;");
    const auto* root = r.valueAs<cql3::ast::Root>();
    REQUIRE(root);
    REQUIRE(root->statements.size() == 2);
    const auto* update =
        cursiv::ast_cast<cql3::ast::Update>(root->statements[0]);
    REQUIRE(update);
    REQUIRE(update->assignments.size() == 4);
    const std::string_view names[] = {"count", "ttl", "uuid", "Count"};
    for (std::size_t i = 0; i < 4; ++i) {
      REQUIRE(update->assignments[i]->counterOp);
      CHECK(update->assignments[i]->counterOp->nameOperand == names[i]);
    }
    CHECK(update->where.size() == 2);
    const auto* select =
        cursiv::ast_cast<cql3::ast::Select>(root->statements[1]);
    REQUIRE(select);
    REQUIRE(select->elements.size() == 3);
    CHECK(select->elements[0]->name == "Count");
    REQUIRE(select->elements[1]->call);
    CHECK(select->elements[1]->call->name == "Fn");
    REQUIRE(select->elements[2]->call);
    CHECK(select->elements[2]->call->name == "count");
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<cql3::Cql3CoreServices,
                                               cql3::Cql3SharedCoreServices,
                                               cql3::install_core_module>();

  cql3_json::run(language.language);
  cql3_terms_selectors::run(language.language);

  const fs::path dir = CURSIV_EXAMPLE_DIR;

  int count = 0;
  for (const fs::directory_entry& entry :
       fs::directory_iterator(dir / "example")) {
    if (!entry.is_regular_file() || entry.path().extension() != ".cql3")
      continue;
    ++count;

    const std::string text = cursiv::test::readFile(entry.path().string());
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, entry.path().filename().string());

    const auto* const root = result.valueAs<cql3::ast::Root>();
    CHECK(root != nullptr);
  }

  REQUIRE(count != 0);

  check_create_table(language, dir);
  check_empty_braces(language);
  check_coverage(language, CURSIV_TEST_DIR);

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "CREATE TABLE t (id int PRIMARY KEY) WITH COMPACT STORAGE "
        "AND comment = 'retained';");
    const cql3::ast::TableOptions* options = nullptr;
    for (const auto* node : parsed.nodes())
      if (const auto* value = cursiv::ast_cast<cql3::ast::TableOptions>(node))
        options = value;

    REQUIRE(options);
    REQUIRE(options->storageModifiers.size() == 1);
    REQUIRE(options->options.size() == 1);
    CHECK(options->options[0]->name == "comment");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("cql3_grammar_test");
}
