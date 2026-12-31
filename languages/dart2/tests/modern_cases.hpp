#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "dart2/ast.hpp"

namespace dart2_audit {
namespace ast = dart2::ast;
template <class T, class Result>
std::vector<const T*> nodes(const Result& result) {
  std::vector<const T*> found;
  for (const auto* node : result.nodes())
    if (const auto* value = cursiv::ast_cast<T>(node)) found.push_back(value);
  return found;
}
template <class Parser>
void modern_cases(const Parser& parser) {
  struct Case {
    std::string_view name;
    std::string_view source;
  };
  static constexpr Case cases[] = {
      {"await-yield-identifiers",
       R"AUDIT(void main() { var sync = 1; var async = 2; var await = 3; var yield = 4; }
)AUDIT"},
      {"bom", R"AUDIT(﻿void main() {}
)AUDIT"},
      {"class-named-interface", R"AUDIT(class C {}
C? interface;
)AUDIT"},
      {"constructor-invocations",
       R"AUDIT(void f() { var a = List<int>.filled(3); var b = Map<String,int>.from(a); var c = List<int>.empty(); }
)AUDIT"},
      {"compared-arguments",
       R"AUDIT(void g() { f(a < b, c > d); f(a < b, c >= d); f(a < b, c > -d); }
)AUDIT"},
      {"generic-argument", R"AUDIT(void g() { f(a < b, c > (d)); }
)AUDIT"},
      {"comments-nested", R"AUDIT(/* first /* nested */ last */ void f() {}
)AUDIT"},
      {"constructor-tearoff", R"AUDIT(class C { C(); }
var maker = C.new;
)AUDIT"},
      {"empty-unit", R"AUDIT(
)AUDIT"},
      {"enhanced-enum",
       R"AUDIT(enum E { a(1), b.named(2); final int value; const E(this.value); const E.named(this.value); int get twice => value * 2; }
)AUDIT"},
      {"enum-interfaces", R"AUDIT(mixin M {}
abstract class I {}
enum E with M implements I { a; }
)AUDIT"},
      {"enum-member-empty", R"AUDIT(enum E { a; }
)AUDIT"},
      {"external-fields",
       R"AUDIT(external int top; class C { external int x; external static int y; }
)AUDIT"},
      {"field-function-parameter",
       R"AUDIT(class C { final void Function() f; C(void this.f()); }
)AUDIT"},
      {"generic-constructor-tearoff",
       R"AUDIT(class C<T> { C.named(); } var f = C<int>.new; var g = C<int>.named;
)AUDIT"},
      {"generic-enum",
       R"AUDIT(enum E<T> { a<int>(1); final T value; const E(this.value); }
)AUDIT"},
      {"generic-lambda", R"AUDIT(void f() { var id = <T>(T x) => x; }
)AUDIT"},
      {"generic-metadata",
       R"AUDIT(class A<T> { const A(); } @A<int>() class C {}
)AUDIT"},
      {"generic-typedef-returnless", R"AUDIT(typedef F<T>(T x);
)AUDIT"},
      {"implicit-mixin", R"AUDIT(mixin M {}
class C with M {}
)AUDIT"},
      {"legacy-typedef", R"AUDIT(typedef int F<T>(T x);
)AUDIT"},
      {"mixin-application", R"AUDIT(mixin M {} class C = Object with M;
)AUDIT"},
      {"nested-generics-and-operators",
       R"AUDIT(void f() { var x = <List<int>>[]; var a = 1 < 2; var b = 8 >> 1; var c = 8 >>> 1; var d = fun<int>(); }
)AUDIT"},
      {"null-aware-index", R"AUDIT(void f() { var x = values?[0]; }
)AUDIT"},
      {"parameter-forms", R"AUDIT(void f(int x, [int y = 2,]) {}
void g({required int x, String y = "v",}) {}
void h(void callback(int v), int n, p) {}
)AUDIT"},
      {"script-bom", R"AUDIT(﻿#!/usr/bin/env dart
void main() {}
)AUDIT"},
      {"script-tag", R"AUDIT(#!/usr/bin/env dart
void main() {}
)AUDIT"},
      {"string-dollar-boundary", R"AUDIT(var a = "abc$foo$bar";
)AUDIT"},
      {"string-interpolation", R"AUDIT(var s = "hello $name ${f(1)}";
)AUDIT"},
      {"super-parameters", R"AUDIT(class B { B(int x,{required int y}); }
class C extends B { C(super.x,{required super.y}); }
)AUDIT"},
      {"symbol-operator", R"AUDIT(var x = #+;
)AUDIT"},
      {"symbol-spaced",
       R"AUDIT(var a = # +; var b = #void; var c = #foo.bar; var d = #[]=;
)AUDIT"},
      {"trailing-parameter-comma", R"AUDIT(void f(int x,) {}
typedef F = void Function(int,);
)AUDIT"},
      {"type-arguments-function", R"AUDIT(void f() { var id = function<int>; }
)AUDIT"},
      {"typed-field-parameters", R"AUDIT(class B { B(int x); }
class C extends B { int value; C(int super.x, int this.value); }
)AUDIT"},
      {"unnamed-library", R"AUDIT(@deprecated library; void main() {}
)AUDIT"},
      {"unsigned-shift", R"AUDIT(void f() { var x = value >>> 2; value >>>= 1; }
)AUDIT"},
  };
  for (const auto& test : cases) {
    const auto result =
        cursiv::test::expectCleanParse(parser, test.source, test.name);
    using namespace ast;
    const auto* unit = cursiv::ast_cast<CompilationUnit>(result.value);
    REQUIRE(unit);
    if (test.name == "implicit-mixin") {
      const auto values = nodes<ClassDecl>(result);
      REQUIRE(values.size() == 1);
      CHECK(!values[0]->superclass);
      CHECK(values[0]->mixins.size() == 1);
    } else if (test.name == "constructor-invocations") {
      const auto values = nodes<ConstructorInvocationExpr>(result);
      REQUIRE(values.size() == 3);
      CHECK(values[0]->constructorName == "filled");
      CHECK(values[1]->constructorName == "from");
      CHECK(values[2]->constructorName == "empty");
    } else if (test.name == "compared-arguments") {
      const auto calls = nodes<CallExpr>(result);
      CHECK(calls.size() == 3);
      for (const auto* call : calls) CHECK(call->args->items.size() == 2);
    } else if (test.name == "generic-argument") {
      const auto calls = nodes<CallExpr>(result);
      REQUIRE(calls.size() == 2);
      CHECK(calls[0]->typeArguments.size() + calls[1]->typeArguments.size() ==
            2);
    } else if (test.name == "constructor-tearoff") {
      CHECK(nodes<ConstructorDecl>(result).size() == 1);
    } else if (test.name == "super-parameters" ||
               test.name == "typed-field-parameters") {
      bool super = false, field = false;
      for (const auto* p : nodes<Param>(result)) {
        super |= p->isSuper && p->name == "x" &&
                 (test.name != "typed-field-parameters" || p->type);
        field |= p->isThis && p->name == "value" && p->type;
      }
      CHECK(super);
      if (test.name == "typed-field-parameters") CHECK(field);
    } else if (test.name == "field-function-parameter") {
      const auto values = nodes<Param>(result);
      REQUIRE(values.size() == 1);
      CHECK(values[0]->isThis);
      CHECK(values[0]->name == "f");
      CHECK(values[0]->type);
      REQUIRE(values[0]->functionSuffix);
      CHECK(values[0]->functionSuffix->params);
    } else if (test.name == "enhanced-enum") {
      const auto values = nodes<EnumDecl>(result);
      REQUIRE(values.size() == 1);
      const auto* e = values[0];
      CHECK(e->members.size() == 4);
      REQUIRE(e->entries.size() == 2);
      CHECK(e->entries[0]->name == "a");
      REQUIRE(e->entries[0]->args);
      CHECK(e->entries[0]->args->items.size() == 1);
      CHECK(e->entries[1]->constructorName == "named");
      REQUIRE(e->entries[1]->args);
      CHECK(e->entries[1]->args->items.size() == 1);
    } else if (test.name == "generic-enum") {
      const auto values = nodes<EnumDecl>(result);
      REQUIRE(values.size() == 1);
      CHECK(values[0]->typeParameters.size() == 1);
      REQUIRE(values[0]->entries.size() == 1);
      CHECK(values[0]->entries[0]->typeArguments.size() == 1);
      CHECK(values[0]->entries[0]->args);
      CHECK(values[0]->members.size() == 2);
    } else if (test.name == "enum-interfaces") {
      const auto values = nodes<EnumDecl>(result);
      REQUIRE(values.size() == 1);
      CHECK(values[0]->mixins.size() == 1);
      CHECK(values[0]->interfaces.size() == 1);
    } else if (test.name == "enum-member-empty") {
      const auto values = nodes<EnumDecl>(result);
      REQUIRE(values.size() == 1);
      CHECK(values[0]->entries.size() == 1);
      CHECK(values[0]->members.empty());
    } else if (test.name == "legacy-typedef" ||
               test.name == "generic-typedef-returnless") {
      const auto values = nodes<TypedefDecl>(result);
      REQUIRE(values.size() == 1);
      CHECK(values[0]->typeParameters.size() == 1);
      REQUIRE(values[0]->functionParams);
      CHECK(values[0]->functionParams->positional.size() == 1);
      CHECK(bool(values[0]->functionReturnType) ==
            (test.name == "legacy-typedef"));
    } else if (test.name == "trailing-parameter-comma") {
      const auto functions = nodes<TopLevelFunction>(result);
      const auto types = nodes<ParamTypeList>(result);
      REQUIRE(functions.size() == 1);
      REQUIRE(functions[0]->params);
      CHECK(functions[0]->params->positional.size() == 1);
      REQUIRE(types.size() == 1);
      CHECK(types[0]->positional.size() == 1);
    } else if (test.name == "script-tag" || test.name == "script-bom") {
      CHECK(unit->scriptTag.starts_with("#!"));
      CHECK(unit->declarations.size() == 1);
    } else if (test.name == "bom") {
      CHECK(unit->declarations.size() == 1);
    } else if (test.name == "generic-lambda") {
      const auto values = nodes<FunctionExpr>(result);
      REQUIRE(values.size() == 1);
      CHECK(values[0]->typeParameters.size() == 1);
      REQUIRE(values[0]->params);
      CHECK(values[0]->params->positional.size() == 1);
      CHECK(values[0]->bodyExpr);
    } else if (test.name == "constructor-tearoff" ||
               test.name == "generic-constructor-tearoff") {
      bool found = false;
      for (const auto* value : nodes<MemberExpr>(result))
        found |= value->property == "new" && value->object &&
                 (test.name != "generic-constructor-tearoff" ||
                  cursiv::ast_cast<TypeApplyExpr>(value->object));
      CHECK(found);
    } else if (test.name == "type-arguments-function") {
      const auto values = nodes<TypeApplyExpr>(result);
      REQUIRE(values.size() == 1);
      CHECK(values[0]->typeArguments.size() == 1);
      CHECK(values[0]->expression);
    } else if (test.name == "symbol-operator" || test.name == "symbol-spaced") {
      const auto values = nodes<SymbolLit>(result);
      CHECK(values.size() == (test.name == "symbol-operator" ? 1u : 4u));
      for (const auto* value : values) CHECK(value->text.starts_with("#"));
    } else if (test.name == "generic-metadata") {
      bool found = false;
      for (const auto* value : nodes<Metadata>(result))
        found |= value->name == "A" && value->typeArguments.size() == 1 &&
                 value->args;
      CHECK(found);
    } else if (test.name == "parameter-forms") {
      bool optional = false, named = false, callback = false;
      for (const auto* value : nodes<ParamList>(result)) {
        optional |= value->optionalPositional.size() == 1 &&
                    value->optionalPositional[0]->defaultValue;
        named |= value->named.size() == 2 && value->named[0]->isRequired &&
                 value->named[1]->defaultValue;
      }
      for (const auto* value : nodes<Param>(result))
        callback |= value->name == "callback" && value->type &&
                    value->functionSuffix && value->functionSuffix->params &&
                    value->functionSuffix->params->positional.size() == 1;
      CHECK(optional);
      CHECK(named);
      CHECK(callback);
    } else if (test.name == "unnamed-library") {
      REQUIRE(unit->libraryName);
      CHECK(unit->libraryName->parts.empty());
      REQUIRE(unit->libraryName->annotations.size() == 1);
      CHECK(unit->libraryName->annotations[0]->name == "deprecated");
      CHECK(unit->declarations.size() == 1);
    } else if (test.name == "external-fields") {
      const auto values = nodes<VarSpec>(result);
      bool staticField = false;
      CHECK(values.size() == 3);
      for (const auto* value : values) {
        CHECK(value->isExternal);
        CHECK(value->type);
        CHECK(value->vars.size() == 1);
        staticField |= value->isStatic;
      }
      CHECK(staticField);
    } else if (test.name == "unsigned-shift") {
      bool found = false;
      for (const auto* value : nodes<BinaryExpr>(result))
        found |= value->op == ">>>";
      CHECK(found);
    } else if (test.name == "string-dollar-boundary") {
      bool foo = false, bar = false;
      for (const auto* value : nodes<Ident>(result)) {
        foo |= value->name == "foo";
        bar |= value->name == "bar";
      }
      CHECK(foo);
      CHECK(bar);
    } else if (test.name == "empty-unit") {
      CHECK(unit->declarations.empty());
      CHECK(!unit->exprEntry);
      CHECK(!unit->stmtEntry);
    }
  }
}
}  // namespace dart2_audit
