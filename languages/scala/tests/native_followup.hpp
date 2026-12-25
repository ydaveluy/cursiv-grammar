#pragma once
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "modern_cases.hpp"
namespace scala_audit {
template <class Parser>
void native_followup(const Parser& parser) {
  using namespace ast;
  for (const auto source :
       {"object P { f(values: _*: _*) }", "object P { f(values: _`*`: _*) }",
        "object P { f(xs: _+) }", "object P { val x=1abc }",
        "object P { val x=1é }",
        "object P { x match { case Some(xs @ _+) => 1 } }",
        "object P { x match { case _+ => 1 } }", "object P { val _+ = 1 }",
        "import a._object T{}", "import a.b._class C"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
  // The native parser represents both spellings as a Typed/WILDCARD_STAR
  // argument, not a second splice marker on the argument list.
  for (const auto* positive :
       {"object P { f(values: _*) }", "object P { f(values: _`*`) }"}) {
    const auto r = cursiv::test::expectCleanParse(parser, positive, positive);
    const auto calls = nodes<CallExpr>(r);
    const auto typed = nodes<AscribeExpr>(r);
    const auto* call = calls.size() == 1 ? calls[0] : nullptr;
    const auto* arg = typed.size() == 1 ? typed[0] : nullptr;
    const auto* value = arg ? cursiv::ast_cast<PathExpr>(arg->value) : nullptr;

    REQUIRE(call);
    REQUIRE(arg);
    REQUIRE(call->args.size() == 1);
    CHECK(call->args[0] == arg);
    REQUIRE(!call->varargsSplice);
    REQUIRE(arg->varargsSplice);
    REQUIRE(!arg->type);
    CHECK(arg->annotations.empty());
    CHECK(arg->parent == call);
    REQUIRE(value);
    CHECK(value->parent == arg);
    REQUIRE(value->path);
    CHECK(value->path->root == "values");
    CHECK(r.cst().text() == positive);
  }
  // The type guard excludes the underscore token, not longer identifiers.
  // Both names are ordinary named types in the native scanner/parser.
  struct TypeCase {
    const char* source;
    const char* name;
  };
  for (const auto probe : {TypeCase{"object P { f(values: _foo) }", "_foo"},
                           TypeCase{"object P { f(values: `_+`) }", "`_+`"}}) {
    const auto r =
        cursiv::test::expectCleanParse(parser, probe.source, probe.source);
    const auto calls = nodes<CallExpr>(r);
    const auto typed = nodes<AscribeExpr>(r);
    const auto* call = calls.size() == 1 ? calls[0] : nullptr;
    const auto* arg = typed.size() == 1 ? typed[0] : nullptr;
    const auto* type = arg ? cursiv::ast_cast<NamedType>(arg->type) : nullptr;

    REQUIRE(call);
    REQUIRE(arg);
    REQUIRE(call->args.size() == 1);
    CHECK(call->args[0] == arg);
    REQUIRE(!arg->varargsSplice);
    REQUIRE(type);
    CHECK(type->parent == arg);
    REQUIRE(type->path);
    CHECK(type->path->root == probe.name);
    CHECK(r.cst().text() == probe.source);
  }
  const char* const source =
      "object P { x match { case name => 1; case Name => 2; case `name` => 3; "
      "case ns.name => 4; case whole @ Some(inner) => 5; "
      "case Some(xs @ _*) => 6; case _foo => 7; case `_+` => 8; case _+y => 9 "
      "}; "
      "f(values: _*); f(values: _`*`); val v=1 abc }";
  const auto result = cursiv::test::expectCleanParse(parser, source, source);
  bool variable = false, stableUpper = false, stableQuoted = false,
       stableQualified = false, bound = false, splice = false;
  for (const auto* n : nodes<VarPattern>(result)) variable |= n->name == "name";
  for (const auto* n : nodes<StablePattern>(result))
    if (n->path) {
      stableUpper |= n->path->root == "Name";
      stableQuoted |= n->path->root == "`name`";
      stableQualified |= n->path->root == "ns" &&
                         n->path->segments.size() == 1 &&
                         n->path->segments[0] == "name";
    }
  for (const auto* n : nodes<BindPattern>(result))
    bound |= n->name == "whole" && n->inner;
  for (const auto* n : nodes<ExtractorPattern>(result))
    splice |= n->varargsSplice && n->varargsBindName == "xs";
  CHECK(variable);
  CHECK(stableUpper);
  CHECK(stableQuoted);
  CHECK(stableQualified);
  CHECK(bound);
  CHECK(splice);
}
}  // namespace scala_audit
