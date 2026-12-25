#pragma once

#include <string>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "erlang/ast.hpp"

namespace erlang_chains {
namespace ast = erlang::ast;

inline void parents(const auto& language, const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  bool okay = true;
  std::unordered_set<const cursiv::AstNode*> seen;

  const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
    if (!seen.insert(&node).second) {
      okay = false;
      return;
    }
    language.astReflection->visitProperties(
        node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
          const bool parent = child.parent == &node;
          const bool contains =
              node.cstNodeId < parsed.cst().size() &&
              child.cstNodeId < parsed.cst().size() &&
              parsed.cst().contains(node.cstNodeId, child.cstNodeId);

          okay &= parent && contains;
          self(self, child);
        });
  };
  visit(visit, *parsed.value);

  CHECK(okay && seen.size() == parsed.nodes().size());
}
inline void run(const auto& language) {
  const std::string source =
      "f(M,R,F) -> M#{a=>F}#{a:=F}(1), R#r.f(2), #r{f=F}#r.f(3), "
      "(F())#{a=>1}, (M#{a=>F})#r.f, (#r{f=F})#{a=>1}, F()(1), "
      "M#{a=>F}(), #{}().";
  const auto parsed = cursiv::test::expectCleanParse(*language.parser, source);

  parents(language, parsed);
  const ast::FunctionClause* clause = nullptr;
  for (const auto* node : parsed.nodes())
    if (const auto* c = cursiv::ast_cast<ast::FunctionClause>(node)) clause = c;
  REQUIRE(clause);
  REQUIRE(clause->body.size() == 9);
  const auto call = [&](std::size_t i) {
    return cursiv::ast_cast<ast::Call>(clause->body[i]);
  };
  const auto* first = call(0);
  const auto* map =
      first ? cursiv::ast_cast<ast::MapExpr>(first->target) : nullptr;
  const auto* innerMap =
      map ? cursiv::ast_cast<ast::MapExpr>(map->base) : nullptr;
  const auto* second = call(1);
  const auto* record =
      second ? cursiv::ast_cast<ast::RecordExpr>(second->target) : nullptr;
  const auto* third = call(2);
  const auto* access =
      third ? cursiv::ast_cast<ast::RecordExpr>(third->target) : nullptr;
  const auto* created =
      access ? cursiv::ast_cast<ast::RecordExpr>(access->base) : nullptr;
  const auto* afterCall = cursiv::ast_cast<ast::MapExpr>(clause->body[3]);
  const auto* afterMap = cursiv::ast_cast<ast::RecordExpr>(clause->body[4]);
  const auto* afterRecord = cursiv::ast_cast<ast::MapExpr>(clause->body[5]);
  const auto* repeatedCall = call(6);
  const auto* emptyCall = call(7);
  const auto* emptyMapCall = call(8);
  const auto* emptyMap =
      emptyMapCall ? cursiv::ast_cast<ast::MapExpr>(emptyMapCall->target)
                   : nullptr;
  REQUIRE(first);
  REQUIRE(first->args.size() == 1);
  REQUIRE(map);
  REQUIRE(map->fields.size() == 1);
  REQUIRE(map->fields[0]->exact);
  REQUIRE(innerMap);
  REQUIRE(innerMap->fields.size() == 1);
  REQUIRE(!innerMap->fields[0]->exact);
  REQUIRE(second);
  REQUIRE(record);
  CHECK(record->name == "r");
  CHECK(record->accessField == "f");
  REQUIRE(record->base);
  REQUIRE(third);
  REQUIRE(access);
  CHECK(access->accessField == "f");
  REQUIRE(created);
  REQUIRE(!created->base);
  CHECK(created->name == "r");
  REQUIRE(created->fields.size() == 1);
  CHECK(created->fields[0]->name == "f");
  REQUIRE(afterCall);
  REQUIRE(cursiv::ast_cast<ast::Call>(afterCall->base));
  REQUIRE(afterMap);
  REQUIRE(cursiv::ast_cast<ast::MapExpr>(afterMap->base));
  REQUIRE(afterRecord);
  REQUIRE(cursiv::ast_cast<ast::RecordExpr>(afterRecord->base));
  REQUIRE(repeatedCall);
  REQUIRE(cursiv::ast_cast<ast::Call>(repeatedCall->target));
  REQUIRE(emptyCall);
  CHECK(emptyCall->args.empty());
  REQUIRE(cursiv::ast_cast<ast::MapExpr>(emptyCall->target));
  REQUIRE(emptyMap);
  REQUIRE(!emptyMap->base);
  CHECK(emptyMap->fields.empty());
  CHECK(emptyMapCall->args.empty());

  for (const char* text :
       {"f(F)->#{}#{a=>F}(1).", "f(F)->#r{}#r{f=F}(1).", "f()->#{}#{}#{}."}) {
    const auto r = cursiv::test::expectCleanParse(*language.parser, text, text);

    parents(language, r);
  }

  for (const char* text :
       {"f(F)->F()#{}.", "f(R)->R#r{}#{}.", "f(M)->M#{}#r{}.", "f()->#r{}#{}.",
        "f()->#{}#r{}.", "f()->#r.f#{}."}) {
    const auto result = language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}
}  // namespace erlang_chains
