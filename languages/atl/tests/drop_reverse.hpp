#pragma once

#include <string>
#include <string_view>
#include <unordered_set>

#include "atl/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"

namespace atl_drop_reverse {
namespace ast = atl::ast;

inline void parents(const auto& language, const cursiv::ParseResult& parsed) {
  REQUIRE(parsed.value);
  REQUIRE(!parsed.value->parent);
  std::unordered_set<const cursiv::AstNode*> seen;
  const auto visit = [&](auto&& self, const cursiv::AstNode& node) {
    REQUIRE(seen.insert(&node).second);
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
  const std::string source = R"ATL(module M;
create OUT:M refining IN:M;
rule Remove { from s:IN!A to drop }
rule Replace {
  from s:IN!A
  to drop
    t:OUT!B in OUT mapsTo s -> (and <- s.a, drop <:= s.b) (normal <- s.c),
    u:OUT!B -> () (),
    v:distinct OUT!B foreach (i in Sequence{1,2}) mapsTo s (normal <- i)
}
rule Empty { from s:IN!A to }
rule Absent { from s:IN!A }
rule Called() { to drop }
)ATL";
  const auto parsed = cursiv::test::expectCleanParse(*language.parser, source);

  parents(language, parsed);
  const auto* module = cursiv::ast_cast<ast::Module>(parsed.value);
  REQUIRE(module);
  REQUIRE(module->elements.size() == 5);
  const auto* remove = cursiv::ast_cast<ast::MatchedRule>(module->elements[0]);
  const auto* replace = cursiv::ast_cast<ast::MatchedRule>(module->elements[1]);
  const auto* empty = cursiv::ast_cast<ast::MatchedRule>(module->elements[2]);
  const auto* absent = cursiv::ast_cast<ast::MatchedRule>(module->elements[3]);
  const auto* called = cursiv::ast_cast<ast::CalledRule>(module->elements[4]);
  REQUIRE(remove);
  REQUIRE(remove->outPattern);
  REQUIRE(remove->outPattern->hasDrop);
  CHECK(remove->outPattern->elements.empty());
  REQUIRE(replace);
  REQUIRE(replace->outPattern);
  REQUIRE(replace->outPattern->hasDrop);
  REQUIRE(replace->outPattern->elements.size() == 3);
  REQUIRE(empty);
  REQUIRE(empty->outPattern);
  REQUIRE(!empty->outPattern->hasDrop);
  CHECK(empty->outPattern->elements.empty());
  REQUIRE(absent);
  REQUIRE(!absent->outPattern);
  REQUIRE(called);
  REQUIRE(called->outPattern);
  REQUIRE(called->outPattern->hasDrop);
  const auto* t = replace->outPattern->elements[0];
  const auto* u = replace->outPattern->elements[1];
  const auto* v = replace->outPattern->elements[2];
  CHECK(t->name == "t");
  REQUIRE(!t->isForEach);
  CHECK(t->inModel == "OUT");
  CHECK(t->mapsTo == "s");
  REQUIRE(t->hasReverseBindings);
  REQUIRE(t->reverseBindings.size() == 2);
  REQUIRE(t->bindings.size() == 1);
  CHECK(u->name == "u");
  REQUIRE(u->hasReverseBindings);
  CHECK(u->reverseBindings.empty());
  CHECK(u->bindings.empty());
  CHECK(v->name == "v");
  REQUIRE(v->isForEach);
  REQUIRE(!v->hasReverseBindings);
  CHECK(v->reverseBindings.empty());
  CHECK(v->mapsTo == "s");
  CHECK(v->iterVar == "i");
  REQUIRE(v->bindings.size() == 1);
  for (unsigned i = 0; i < 2; ++i) {
    const auto* binding = t->reverseBindings[i];
    const auto* member = cursiv::ast_cast<ast::MemberAccess>(binding->value);
    const auto* object =
        member ? cursiv::ast_cast<ast::NameRef>(member->object) : nullptr;
    CHECK(binding->name == (i ? "drop" : "and"));
    CHECK(binding->isAssignment == (i == 1));
    REQUIRE(member);
    CHECK(member->name == (i ? "b" : "a"));
    REQUIRE(object);
    CHECK(object->name == "s");
  }
  CHECK(t->bindings[0]->name == "normal");
  REQUIRE(!t->bindings[0]->isAssignment);
  CHECK(v->bindings[0]->name == "normal");

  const std::string prefix =
      "module M; create OUT:M refining IN:M; rule R { from s:IN!A to ";
  for (const char* tail :
       {"drop, t:OUT!B", "drop drop", "t:OUT!B -> x", "t:OUT!B -> (a s.a)",
        "t:OUT!B -> (a <- s.a,)", "t:OUT!B (a <- s.a) -> (b <- s.b)",
        "t:distinct OUT!B foreach(i in Sequence{1}) -> (a <- i)"}) {
    const std::string text = prefix + tail + " }";
    const auto invalid = language.parser->parse(text, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
}
}  // namespace atl_drop_reverse
