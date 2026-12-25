#pragma once

#include <string>
#include <string_view>
#include <unordered_set>

#include "cql3/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace cql3_json {
namespace ast = cql3::ast;

inline void parents(const auto& language, const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) -> void {
    const bool first_visit = seen.insert(&node).second;
    CHECK(first_visit);
    if (!first_visit) return;
    language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          CHECK(child.parent == &node);
          CHECK(parsed.cst().contains(node.cstNodeId, child.cstNodeId));
          self(self, child);
        });
  };
  visit(visit, *parsed.value);
  CHECK(seen.size() == parsed.nodes().size());
}
inline void run(const auto& language) {
  const std::string source = R"CQL(INSERT INTO ks.t JSON '{"k":1}';
INSERT INTO t JSON ? DEFAULT NULL IF NOT EXISTS USING TTL 90 AND TIMESTAMP :ts;
INSERT INTO t JSON :payload DEFAULT UNSET;
INSERT INTO t (k,v) VALUES (1,'x') IF NOT EXISTS USING TIMESTAMP 4;
)CQL";
  const auto parsed = cursiv::test::expectCleanParse(*language.parser, source);

  parents(language, parsed);
  const auto* root = cursiv::ast_cast<ast::Root>(parsed.value);
  REQUIRE(root);
  REQUIRE(root->statements.size() == 4);
  const auto* first = cursiv::ast_cast<ast::Insert>(root->statements[0]);
  const auto* second = cursiv::ast_cast<ast::Insert>(root->statements[1]);
  const auto* third = cursiv::ast_cast<ast::Insert>(root->statements[2]);
  const auto* ordinary = cursiv::ast_cast<ast::Insert>(root->statements[3]);
  const auto* json =
      first ? cursiv::ast_cast<ast::StringLit>(first->jsonValue) : nullptr;
  const auto* positional =
      second ? cursiv::ast_cast<ast::BindMarker>(second->jsonValue) : nullptr;
  const auto* named =
      third ? cursiv::ast_cast<ast::BindMarker>(third->jsonValue) : nullptr;
  const auto* timestamp =
      second && second->using_
          ? cursiv::ast_cast<ast::BindMarker>(second->using_->timestamp)
          : nullptr;
  const auto* ttl = second && second->using_
                        ? cursiv::ast_cast<ast::IntLit>(second->using_->ttl)
                        : nullptr;
  REQUIRE(first);
  CHECK(first->keyspace == "ks");
  CHECK(first->table == "t");
  REQUIRE(json);
  CHECK(json->value == "{\"k\":1}");
  CHECK(first->jsonDefault == ast::JsonDefault::none_);
  CHECK(first->columns.empty());
  CHECK(first->values.empty());
  REQUIRE(second);
  REQUIRE(positional);
  CHECK(positional->name.empty());
  CHECK(second->jsonDefault == ast::JsonDefault::null_);
  REQUIRE(second->ifNotExists);
  REQUIRE(timestamp);
  CHECK(timestamp->name == "ts");
  REQUIRE(ttl);
  CHECK(ttl->value == "90");
  REQUIRE(third);
  REQUIRE(named);
  CHECK(named->name == "payload");
  CHECK(third->jsonDefault == ast::JsonDefault::unset_);
  REQUIRE(ordinary);
  REQUIRE(!ordinary->jsonValue);
  CHECK(ordinary->jsonDefault == ast::JsonDefault::none_);
  REQUIRE(ordinary->columns.size() == 2);
  REQUIRE(ordinary->values.size() == 2);
  REQUIRE(ordinary->ifNotExists);
  REQUIRE(ordinary->using_);

  for (const char* text : {"insert into t json :p default null;",
                           "INSERT INTO t JSON ? DEFAULT UNSET;"}) {
    const auto result =
        cursiv::test::expectCleanParse(*language.parser, text, text);

    parents(language, result);
  }
  for (const char* text :
       {"INSERT INTO t VALUES (1);", "INSERT INTO t (k) JSON '{}';",
        "INSERT INTO t JSON 1;", "INSERT INTO t JSON NULL;",
        "INSERT INTO t JSON TRUE;", "INSERT INTO t JSON 0x01;",
        "INSERT INTO t JSON uuid();", "INSERT INTO t JSON '{}' DEFAULT;",
        "INSERT INTO t JSON '{}' DEFAULT true;",
        "INSERT INTO t JSON '{}' DEFAULT NULL DEFAULT UNSET;",
        "INSERT INTO t JSON '{}' IF NOT EXISTS DEFAULT NULL;",
        "INSERT INTO t (k) VALUES (1) DEFAULT NULL;"}) {
    const auto result = language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace cql3_json
