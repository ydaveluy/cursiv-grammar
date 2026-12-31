#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
inline void rego_native_followup(const rego::RegoCoreServices& services) {
  for (const auto source :
       {"package audit\np := data.default\n",
        "package audit\ndefault.foo := 1\n",
        "package audit\np if {package.foo}\n",
        "package audit\nimport data.default as x\n", "package audit\np := .5\n",
        "package audit\nimport input.request as req\n",
        "package audit\nimport future.keywords\n",
        "package audit\nimport future[\"keywords\"].in\n",
        "package audit\nimport future.keywords.every\n",
        "package audit\nimport future.keywords.contains\n",
        "package audit\nimport future.keywords.if\n",
        "package audit\nimport rego[\"v1\"]\n",
        "package audit\np := [,1]\n", "package audit\np if {}\n",
        "package audit\np := [1](2)\n",
        "package audit\ndefault p := [x | x:=1]\n",
        "package a[\"b\"]\nimport data[\"a\"] as b\np:=true\n",
        "package audit\nif := 1\ncontains := 2\nin := 3\nevery := 4\n"}) {
    cursiv::test::expectCleanParse(*services.parser, source, source);

    CHECK(cursiv::test::validationHelper(services, source).diagnostics.empty());
  }
  for (const auto source :
       {"package audit\np := package.foo\n", "package audit\np := true.x\n",
        "package audit\nimport data.default\n",
        "package audit\ndefault f(x,x) := true\n", "package audit\np := [,]\n",
        "package audit\np:=not\n", "package audit\nwith:=1\n",
        "package audit\np:=package\n", "package a[x]\n", "package a[1]\n",
        "package audit\nimport data.a[x]\n",
        "import foo.bar\n",
        "package audit\nimport x as y\n",
        "package audit\nimport future\n",
        "package audit\nimport future.rules\n",
        "package audit\nimport future.keywords.unknown\n",
        "package audit\nimport future.keywords.if as cond\n",
        "package audit\nimport rego\n",
        "package audit\nimport rego.v2\n",
        "package audit\nimport rego.v1 as v\n",
        "package audit\nimport rego.v1.x\n",
        "package audit\nimport data.a as b.c\n",
        "package audit\ndefault p:=f(1)\n",
        "package audit\ndefault p:={\"a\":x}\n", "package audit\np:=1(2)\n",
        "package audit\np:=f()(2)\n",
        "package audit\np contains x if {x:=1} else:=2\n",
        "package audit\np:=[x | ]\n"})
    CHECK(
        !cursiv::test::validationHelper(services, source).diagnostics.empty());
  for (const auto* head : {"p", "f(x)", "f(_,_)", "p[x]", "p.a", "p[\"a\"]"}) {
    const std::string rule = std::string("package p\ndefault ") + head;
    for (const auto* tail : {" = true if {true}\n", " := [] if\n{ true }\n"}) {
      const auto checked = cursiv::test::validationHelper(services, rule + tail);
      CHECK(!checked.diagnostics.empty());
    }
  }
  for (const auto* text :
       {"package p\ndefault p := 0\nif := true\n",
        "package p\ndefault p := true\nif {true}\n",
        "package p\ndefault p := 0\np := 1 if { true }\n",
        "package p\ndefault p := 0 iffy {true}\n",
        "package p\nimport future.keywords.if\ndefault p = true if.x {true}\n"}) {
    cursiv::test::expectCleanParse(*services.parser, text, text);
    CHECK(cursiv::test::validationHelper(services, text).diagnostics.empty());
  }
  for (const auto* path : {"future.keywords.if", "future[\"keywords\"].if",
                           "future.keywords", "rego.v1"}) {
    const auto text = std::string("package p\nimport ") + path +
                      "\ndefault p = true # comment\nif {true}\n";
    const auto checked = cursiv::test::validationHelper(services, text);
    REQUIRE(checked.diagnostics.size() == 1);
    CHECK(checked.diagnostics.front().code == "rego.keyword-rule");
  }
  for (const auto* source :
       {"package p\nimport future.keywords.if\nif := true\n",
        "package p\nimport future.keywords\nif {true}\n",
        "package p\nimport future.keywords.every\ndefault p := 0\nif {true}\n",
        "package p\nimport rego.v1\np if {true} {false}\n",
        "package p\nimport rego.v1\np if {true} else := false\n",
        "package p\nimport rego.v1\nf(x) if {true} else if {false}\n",
        "package p\nimport rego.v1\nif.x := true\n"})
    CHECK(cursiv::test::validationHelper(services, source).diagnostics.empty());
  for (const auto* body :
       {"p {true}", "p.x {true}", "p[x] {true}", "f(x) {true}",
        "p contains x {true}", "p if {true} else {false}",
        "p if {true} else := false {true}"}) {
    const auto text = std::string("package p\nimport rego.v1\n") + body;
    const auto checked = cursiv::test::validationHelper(services, text);
    REQUIRE(checked.diagnostics.size() == 1);
    CHECK(checked.diagnostics.front().code == "rego.missing-if");
  }
  const std::string source = "package audit\np if {}\n";
  const auto r = services.parser->parse(source, cursiv::kNoCancel);
  const auto* d = r.valueAs<rego::ast::Document>();
  const auto* rule = d && d->statements.size() == 2
                         ? cursiv::ast_cast<rego::ast::Rule>(d->statements[1])
                         : nullptr;
  const auto* body =
      rule && rule->bodies.size() == 1 ? rule->bodies[0] : nullptr;
  const auto* q = body ? body->body : nullptr;
  const auto* lit = q && q->literals.size() == 1
                        ? cursiv::ast_cast<rego::ast::Literal>(q->literals[0])
                        : nullptr;
  REQUIRE(lit);
  REQUIRE(lit->expr);
  REQUIRE(cursiv::ast_cast<rego::ast::ObjectLit>(lit->expr->first));
  CHECK(r.cst().text() == source);
}
