#pragma once

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "sqlite/CoreServices.hpp"
#include "sqlite/ast.hpp"
namespace native_followup {
inline void run() {
  const auto language = cursiv::createLanguage<sqlite::SqliteCoreServices,
                                               sqlite::SqliteSharedCoreServices,
                                               sqlite::install_core_module>();
  const auto& parser = *language.language.parser;
  for (const auto source :
       {"SELECT 1abc;", "SELECT 1e;", "SELECT 0x_FF;", "SELECT 1_;",
        "SELECT 1__2;", "SELECT 1é;", "SELECT 1$;", "SELECT 1e2x;",
        "SELECT 0x10000000000000000;", "SELECT 0X1_0000_0000_0000_0000;",
        "CREATE TABLE select(x);", "CREATE TABLE returning(x);",
        "SELECT select;", "SELECT 1 SELECT 2;",
        "CREATE TABLE x(a) CREATE TABLE y(b);"}) {
    const auto r = parser.parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  const auto r = cursiv::test::expectCleanParse(
      parser,
      ";;CREATE TABLE window(filter,over,left,indexed,abort);;"
      "CREATE TABLE \"select\"(\"from\"); SELECT 1_2,0xF_F,1.2e+3 "
      "alias,1'joined';;");

  const auto* root = r.valueAs<sqlite::ast::Script>();
  const auto* sel = root && root->statements.size() == 3
                        ? cursiv::ast_cast<sqlite::ast::Select>(
                              root->statements[2]->statement)
                        : nullptr;
  const auto* core = sel && !sel->parts.empty() ? sel->parts[0]->core : nullptr;
  REQUIRE(core);
  REQUIRE(core->columns.size() == 4);
  CHECK(core->columns[2]->alias == "alias");
  CHECK(core->columns[3]->alias == "joined");
  REQUIRE(cursiv::ast_cast<sqlite::ast::NumberLit>(core->columns[0]->value));
  CHECK(cursiv::ast_cast<sqlite::ast::NumberLit>(core->columns[0]->value)
            ->value == "1_2");
  cursiv::test::expectCleanParse(
      parser, "SELECT 0xFFFFFFFFFFFFFFFF, 0X0000_0000_FFFF_FFFF_FFFF_FFFF;");

  const auto joined = cursiv::test::expectCleanParse(
      parser, "SELECT j.a FROM (t1 JOIN t2 USING(a)) AS j;");
  const auto* joinedRoot = joined.valueAs<sqlite::ast::Script>();
  const auto* joinedSelect = joinedRoot && joinedRoot->statements.size() == 1
                                 ? cursiv::ast_cast<sqlite::ast::Select>(
                                       joinedRoot->statements[0]->statement)
                                 : nullptr;
  const auto* first = joinedSelect && !joinedSelect->parts.empty() &&
                              joinedSelect->parts[0]->core->from
                          ? joinedSelect->parts[0]->core->from->first
                          : nullptr;

  REQUIRE(first);
  CHECK(first->alias == "j");
  REQUIRE(first->join);
  REQUIRE(first->join->steps.size() == 1);
  cursiv::test::expectCleanParse(
      parser,
      "PRAGMA foreign_keys=ON; PRAGMA journal_mode=DELETE; PRAGMA x=DEFAULT;");

  const auto attachment = cursiv::test::expectCleanParse(
      parser,
      "ATTACH ':memory:' AS ('aux'||'1') KEY 'ignored'; DETACH ('aux'||'1');");
  const auto* attachRoot = attachment.valueAs<sqlite::ast::Script>();
  const auto* attach = attachRoot && attachRoot->statements.size() == 2
                           ? cursiv::ast_cast<sqlite::ast::AttachStmt>(
                                 attachRoot->statements[0]->statement)
                           : nullptr;
  const auto* detach = attachRoot && attachRoot->statements.size() == 2
                           ? cursiv::ast_cast<sqlite::ast::DetachStmt>(
                                 attachRoot->statements[1]->statement)
                           : nullptr;

  REQUIRE(attach);
  REQUIRE(cursiv::ast_cast<sqlite::ast::BinaryExpr>(attach->schemaExpr));
  REQUIRE(attach->key);
  REQUIRE(detach);
  CHECK(cursiv::ast_cast<sqlite::ast::BinaryExpr>(detach->schemaExpr));
}
}  // namespace native_followup
