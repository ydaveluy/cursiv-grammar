#pragma once

#include <string>
#include <unordered_set>

#include "aql/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace aql_upsert {
namespace ast = aql::ast;

inline void parents(const cursiv::AstReflection& reflection,
                    const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
    REQUIRE(seen.insert(&node).second);
    reflection.visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          CHECK(child.parent == &node);
          CHECK(parsed.cst().contains(node.cstNodeId, child.cstNodeId));
          self(self, child);
        });
  };
  visit(visit, *parsed.value);
  CHECK(seen.size() == parsed.nodes().size());
}
inline void run(const cursiv::Parser& parser,
                const cursiv::AstReflection& reflection) {
  const std::string source =
      "UPSERT FILTER CURRENT.name == @name INSERT {name:@name} "
      "UPDATE {hits:OLD.hits+1} IN users OPTIONS {keepNull:false} RETURN NEW";
  const auto parsed = cursiv::test::expectCleanParse(parser, source);

  parents(reflection, parsed);
  const auto* query =
      cursiv::ast_cast<ast::DataModificationQuery>(parsed.value);
  const auto* upsert = query ? query->upsert_ : nullptr;
  const auto* comparison =
      upsert ? cursiv::ast_cast<ast::BinaryExpr>(upsert->search) : nullptr;
  const auto* field =
      comparison ? cursiv::ast_cast<ast::DotExpr>(comparison->left) : nullptr;
  const auto* parameter =
      comparison ? cursiv::ast_cast<ast::BindParamRef>(comparison->right)
                 : nullptr;
  const auto* insert =
      upsert ? cursiv::ast_cast<ast::ObjectLit>(upsert->insert_) : nullptr;
  const auto* modify =
      upsert ? cursiv::ast_cast<ast::ObjectLit>(upsert->modify) : nullptr;
  const auto* sum =
      modify && modify->pairs.size() == 1
          ? cursiv::ast_cast<ast::BinaryExpr>(modify->pairs[0]->value)
          : nullptr;
  REQUIRE(query);
  REQUIRE(upsert);
  REQUIRE(upsert->isFilter);
  REQUIRE(upsert->isUpdate);
  REQUIRE(comparison);
  CHECK(comparison->op == ast::BinOp::eq);
  REQUIRE(field);
  CHECK(field->field == "name");
  REQUIRE(parameter);
  CHECK(parameter->name == "@name");
  REQUIRE(insert);
  REQUIRE(insert->pairs.size() == 1);
  CHECK(insert->pairs[0]->key == "name");
  REQUIRE(sum);
  CHECK(sum->op == ast::BinOp::add);
  REQUIRE(upsert->target);
  CHECK(upsert->target->name == "users");
  REQUIRE(upsert->options);
  REQUIRE(upsert->options->value);
  REQUIRE(upsert->options->value->pairs.size() == 1);
  REQUIRE(query->return_);

  struct Positive {
    const char* source;
    bool filter;
    bool update;
    bool bind;
    bool collection = false;
  };
  for (const auto& test :
       {Positive{"UPSERT {name:@name} INSERT @doc UPDATE @patch IN users",
                 false, true, false},
        Positive{
            "UPSERT @search INSERT {} REPLACE {} INTO @@collection RETURN OLD",
            false, false, true},
        Positive{"UPSERT @@search INSERT {} UPDATE {} IN users", false, true,
                 false, true},
        Positive{
            "UPSERT FILTER CURRENT.age >= 18 INSERT {} REPLACE {} IN users",
            true, false, false},
        Positive{"upsert filter @predicate insert {} update {} in users", true,
                 true, true}}) {
    const auto result =
        cursiv::test::expectCleanParse(parser, test.source, test.source);

    parents(reflection, result);
    const auto* q = cursiv::ast_cast<ast::DataModificationQuery>(result.value);
    const auto* op = q ? q->upsert_ : nullptr;
    REQUIRE(op);
    CHECK(op->isFilter == test.filter);
    CHECK(op->isUpdate == test.update);
    REQUIRE((cursiv::ast_cast<ast::BindParamRef>(op->search) != nullptr) ==
            test.bind);
    REQUIRE((cursiv::ast_cast<ast::CollectionRef>(op->search) != nullptr) ==
            test.collection);
    CHECK(test.filter || test.bind || test.collection ||
          cursiv::ast_cast<ast::ObjectLit>(op->search));
  }
  for (const char* text : {"UPSERT 1 INSERT {} UPDATE {} IN users",
                           "UPSERT true INSERT {} UPDATE {} IN users",
                           "UPSERT null INSERT {} UPDATE {} IN users",
                           "UPSERT [] INSERT {} UPDATE {} IN users",
                           "UPSERT F() INSERT {} UPDATE {} IN users",
                           "UPSERT @search + 1 INSERT {} UPDATE {} IN users",
                           "UPSERT FILTER INSERT {} UPDATE {} IN users",
                           "UPSERT FILTER CURRENT.x == 1 UPDATE {} IN users"}) {
    const auto result = parser.parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace aql_upsert
