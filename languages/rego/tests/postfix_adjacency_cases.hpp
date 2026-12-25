#pragma once

#include <string_view>
#include <unordered_set>
#include <utility>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"

namespace postfix_adjacency_cases {
inline void run(const rego::RegoCoreServices& services) {
  struct Case {
    const char* id;
    const char* source;
    bool valid;
  };
  const Case cases[] = {
      {"tight-ref", "package audit\np := data.x\n", true},
      {"bracket-inside-space", "package audit\np := data[ 0 ].x\n", true},
      {"bracket-inside-line", "package audit\np := data[\n0\n].x\n", true},
      {"tight-call", "package audit\np := f(1)\n", true},
      {"call-inside-space", "package audit\np := f( 1 )\n", true},
      {"call-then-index", "package audit\np := f(1)[0]\n", true},
      {"collection-call", "package audit\np := [1](2)\n", true},
      {"keyword-tail", "package audit\np := data.default\n", true},
      {"empty-set", "package audit\np := set( )\n", true},
      {"space-before-dot", "package audit\np := data .x\n", false},
      {"space-after-dot", "package audit\np := data. x\n", false},
      {"line-before-dot", "package audit\np := data\n.x\n", false},
      {"space-before-bracket", "package audit\np := data [0]\n", false},
      {"space-before-call", "package audit\np := f (1)\n", false},
      {"call-space-index", "package audit\np := f(1) [0]\n", false},
      {"call-space-dot-name", "package audit\np := f(1). x\n", false},
      {"path-space-dot", "package audit\np := data[0] .x\n", false},
      {"comment-before-dot", "package audit\np := data#comment\n.x\n", false},
      {"comment-after-dot", "package audit\np := data.#comment\nx\n", false},
      {"parenthesized-space-path", "package audit\np := (data .x)\n", false},
      {"spaced-empty-set", "package audit\np := set ( )\n", false},
      {"head-call-first-gap", "package audit\nf (x) := x\n", false},
      {"head-call-first-LF", "package audit\nf\n(x) := x\n", false},
      {"head-dot-first-gap", "package audit\np .x := 1\n", false},
      {"head-index-first-gap", "package audit\np [x] := 1\n", false},
      {"head-dot-internal-gap", "package audit\np . x := 1\n", false},
      {"head-two-dot-gap", "package audit\np.x .y := 1\n", false},
      {"head-call-after-dot-gap", "package audit\nf.x (a) := a\n", true},
      {"head-dot-call-tight", "package audit\nf .x(a) := a\n", false},
      {"head-dot-call-gap", "package audit\nf .x (a) := a\n", false},
      {"head-index-next-dot-tight", "package audit\np [x].y := 1\n", false},
      {"head-index-next-dot-gap", "package audit\np [x] .y := 1\n", false},
      {"package-path-space", "package a .b\np:=1\n", false},
      {"import-path-space", "package audit\nimport data .a\np:=1\n", false},
      {"function-spaced-body", "package audit\nf (x) := x if {true}\n", true},
      {"function-LF-body", "package audit\nf\n(x) := x if {true}\n", true},
      {"head-dot-space-body", "package audit\np .x := 1 if {true}\n", true},
      {"head-index-space-body", "package audit\np [x] := 1 if {x:=1}\n", true},
      {"head-dot-name-space-body", "package audit\np. x := 1 if {true}\n",
       false},
      {"head-path-call-space-body", "package audit\nf.x (a) := a if {true}\n",
       true},
      {"default-call-space", "package audit\ndefault f (x) := true\n", true},
      {"contains-index-space", "package audit\np [x] contains y\n", true},
      {"contains-dot-space", "package audit\np .x contains 1\n", true},
      {"contains-index-space-body",
       "package audit\np [x] contains y if {x:=1; y:=2}\n", true},
      {"head-space-dot-tight-call-body",
       "package audit\nf .x(a) := a if {true}\n", true},
      {"head-internal-dot-gap-body", "package audit\nf.x .y := 1 if {true}\n",
       false},
      {"head-internal-name-gap-body", "package audit\np[x]. y := 1 if {x:=1}\n",
       false},
      {"default-index-space", "package audit\ndefault p [x] := true\n", true},
      {"head-dot-space-v0-body", "package audit\np .x {true}\n", true},
      {"call-space-v0-body", "package audit\nf (x) = x {true}\n", true},
      {"tight-function-body", "package audit\nf(x) := x if {true}\n", true},
      {"tight-ref-body", "package audit\np.x := 1 if {true}\n", true},
      {"tight-default", "package audit\ndefault f(x) := true\n", true},
      {"tight-function-fact", "package audit\nf.x(a) := a\n", true},
      {"empty-call-fact", "package audit\nf()\n", false},
      {"empty-call-value", "package audit\nf() := true\n", true},
      {"empty-call-contains", "package audit\np() contains x\n", false},
      {"spaced-empty-fact", "package audit\nf () := true\n", false},
      {"spaced-empty-body", "package audit\nf () := true if {true}\n", true},
      {"empty-call-if", "package audit\nf() if {true}\n", true},
      {"path-empty-call-value", "package audit\nf.x() := true\n", true},
      {"path-empty-call-contains", "package audit\nf.x() contains x\n", false},
      {"keyword-head-tight", "package audit\npackage.foo if {true}\n", true},
      {"keyword-head-gap", "package audit\npackage .foo if {true}\n", false},
      {"keyword-head-index-tight", "package audit\nimport[\"x\"] if {true}\n",
       true},
      {"keyword-head-index-gap", "package audit\nimport [\"x\"] if {true}\n",
       false},
      {"keyword-literal-tight", "package audit\np if {package.foo}\n", true},
      {"keyword-literal-gap", "package audit\np if {package .foo}\n", false},
  };
  for (const auto& test : cases) {
    const auto v = cursiv::test::validationHelper(services, test.source);
    const auto& r = v.document->parseResult;
    const bool clean =
        r.accepted && !r.cst().recovered() && v.diagnostics.empty();
    CHECK(clean == test.valid);
    if (!clean) continue;
    const auto* root = r.valueAs<rego::ast::Document>();
    REQUIRE(root);
    CHECK(root->parent == v.document.get());
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;

    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      services.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            const bool parent = child.parent == &node;
            const bool contained =
                node.cstNodeId < r.cst().size() &&
                child.cstNodeId < r.cst().size() &&
                r.cst().contains(node.cstNodeId, child.cstNodeId);

            owned &= parent && contained;
            self(self, child);
          });
    };
    walk(walk, *root);

    REQUIRE(owned);
    REQUIRE(seen.size() == r.nodes().size());
    if (std::string_view(test.id) == "function-spaced-body") {
      const auto* rule =
          root->statements.size() == 2
              ? cursiv::ast_cast<rego::ast::Rule>(root->statements[1])
              : nullptr;
      const auto* parameter =
          rule && rule->params.size() == 1
              ? cursiv::ast_cast<rego::ast::Ref>(rule->params[0])
              : nullptr;
      REQUIRE(rule);
      CHECK(rule->name == "f");
      REQUIRE(parameter);
      CHECK(parameter->name == "x");
      REQUIRE(rule->bodies.size() == 1);
      REQUIRE(rule->bodies[0]->hasIf);
      REQUIRE(rule->hasParams);
    }
    if (std::string_view(test.id) == "head-call-after-dot-gap" ||
        std::string_view(test.id) == "head-path-call-space-body") {
      const bool third =
          std::string_view(test.id) == "head-path-call-space-body";
      const auto* first =
          root->statements.size() == (third ? 4u : 3u)
              ? cursiv::ast_cast<rego::ast::Rule>(root->statements[1])
              : nullptr;
      const auto* query =
          first ? cursiv::ast_cast<rego::ast::QueryStmt>(root->statements[2])
                : nullptr;
      const auto* literal =
          query && query->body && query->body->literals.size() == 1
              ? cursiv::ast_cast<rego::ast::Literal>(query->body->literals[0])
              : nullptr;
      const auto* later =
          third && first
              ? cursiv::ast_cast<rego::ast::Rule>(root->statements[3])
              : nullptr;
      REQUIRE(first);
      CHECK(first->name == "f");
      REQUIRE(!first->hasParams);
      REQUIRE(first->parts.size() == 1);
      REQUIRE(literal);
      REQUIRE(literal->expr);
      REQUIRE(literal->expr->rest.size() == 1);
      CHECK(literal->expr->rest[0]->op == ":=");
      REQUIRE(!third ||
              (later && later->name == "if" && later->bodies.size() == 1));
    }
    if (std::string_view(test.id) == "empty-call-value" ||
        std::string_view(test.id) == "spaced-empty-body" ||
        std::string_view(test.id) == "empty-call-if" ||
        std::string_view(test.id) == "path-empty-call-value") {
      const auto* rule =
          root->statements.size() == 2
              ? cursiv::ast_cast<rego::ast::Rule>(root->statements[1])
              : nullptr;
      REQUIRE(rule);
      REQUIRE(rule->hasParams);
      CHECK(rule->params.empty());
    }
  }
  for (const auto& c :
       {std::pair{"package audit\nf (x) := x\n", "rego.module-rule-name"},
        std::pair{"package audit\nf()\n", "rego.module-rule-arguments"},
        std::pair{"package audit\np() contains x\n",
                  "rego.function-contains"}}) {
    const auto v = cursiv::test::validationHelper(services, c.first);
    const auto& r = v.document->parseResult;
    bool found = false;
    for (const auto& d : v.diagnostics)
      found |= d.code && d.code->isString() && d.code->string() == c.second;
    REQUIRE(r.accepted);
    REQUIRE(!r.cst().recovered());
    CHECK(r.diagnostics.empty());
    CHECK(found);
  }
  const auto r = cursiv::test::expectCleanParse(
      *services.parser, "package audit\np := f(data[ 0 ].x).y\n");
  const auto* root = r.valueAs<rego::ast::Document>();
  const auto* rule =
      root && root->statements.size() == 2
          ? cursiv::ast_cast<rego::ast::Rule>(root->statements[1])
          : nullptr;
  const auto* outer =
      rule ? cursiv::ast_cast<rego::ast::AccessExpr>(rule->value) : nullptr;
  const auto* call =
      outer ? cursiv::ast_cast<rego::ast::Call>(outer->target) : nullptr;
  const auto* target =
      call ? cursiv::ast_cast<rego::ast::Ref>(call->target) : nullptr;
  const auto* member =
      call && call->args.size() == 1
          ? cursiv::ast_cast<rego::ast::AccessExpr>(call->args[0])
          : nullptr;
  const auto* index =
      member ? cursiv::ast_cast<rego::ast::AccessExpr>(member->target)
             : nullptr;
  const auto* y = outer && outer->parts.size() == 1
                      ? std::get_if<std::string_view>(&outer->parts[0])
                      : nullptr;
  const auto* x = member && member->parts.size() == 1
                      ? std::get_if<std::string_view>(&member->parts[0])
                      : nullptr;
  CHECK(root && !root->parent && rule && rule->name == "p" && target &&
        target->name == "f" && index && index->parts.size() == 1 && y &&
        *y == "y" && x && *x == "x");
}
}  // namespace postfix_adjacency_cases
