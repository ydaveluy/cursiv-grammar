#pragma once

#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "native_regressions.hpp"
#include "objc/CoreServices.hpp"
#include "objc/ast.hpp"

namespace objc_followup {
inline void run(const objc::ObjcCoreServices& services) {
  const auto check = [&](std::string_view source) {
    const auto result = services.parser->parse(source, cursiv::kNoCancel);
    const bool clean = result.accepted && !result.cst().recovered() &&
                       result.diagnostics.empty();

    return clean;
  };
  for (const auto* source :
       {"@ interface Root\n@ end\n",
        "@ interface Root\n@ property int x;\n@ end\n",
        "void f(void) { SEL s = @ selector(if:); }",
        "void f(void) { @ try {} @ catch (...) {} @ finally {} }",
        "void f(id x) { @ synchronized(x) {} @ autoreleasepool {} }",
        "int \\u03B1;", "int if\\u00E9;", "void f(void) { if\\\n (1) {} }",
        "@interface Root\n- (void)if:(int)x;\n@end\n"})
    CHECK(check(source));
  const std::string source =
      "void f(void) { SEL s = @ /*gap*/ selector(if:); }";
  const auto result =
      cursiv::test::expectCleanParse(*services.parser, source, source);
  const auto selectors = objc_native::nodes<objc::ast::SelectorExpr>(result);

  REQUIRE(selectors.size() == 1);
  REQUIRE(selectors[0]->parts.size() == 1);
  CHECK(selectors[0]->parts[0]->name == "if");
  CHECK(selectors[0]->parts[0]->parent == selectors[0]);
  const auto storage =
      cursiv::test::expectCleanParse(*services.parser, "int register;");
  const auto declarations = objc_native::nodes<objc::ast::Declaration>(storage);

  REQUIRE(declarations.size() == 1);
  CHECK(declarations[0]->declarators.empty());
  // A name alone in parentheses is a type before an operand, a value as an
  // argument or before what may only follow one.
  for (const auto& [text, casts] :
       std::initializer_list<std::pair<std::string_view, std::size_t>>{
           {"(b)(c)", 1},
           {"(b)([c d])", 1},
           {"(b)-c", 1},
           {"(b)*c", 1},
           {"(b)&c", 1},
           {"g((b)(c), b)", 1},
           {"g(b)", 0},
           {"(b) && c", 0},
           {"(b /* name */) /* gap */ && (int)c", 1},
           {"(b)&&c", 0},
           {"(b) += c", 0},
           {"(b)->c", 0},
           {"(b)--", 0},
           {"(b)[0]", 0},
           {"(b + c)(d)", 0}}) {
    const auto cast = cursiv::test::expectCleanParse(
        *services.parser, "void f(void) { a = " + std::string(text) + "; }");
    CHECK(objc_native::nodes<objc::ast::CastExpr>(cast).size() == casts);
  }
  // A name before a body belongs to the enum, one before parameters to a
  // function, an ownership word after a declarator is a macro; `self`, `super`
  // and the property words are names as any other.
  const auto items = cursiv::test::expectCleanParse(
      *services.parser,
      "typedef enum _Kind { A, B } Kind; enum _Kind first = A;"
      "typedef void (^Done)(int a, Foo *b); int f(int a) { return a; }"
      "*g(a) int a; { }"
      "int i(void) __weak; id j __strong;"
      "@interface K @property (nonatomic, direct, nullable, getter=copy) id x;"
      "@end @implementation K enum E { C } last; static int h(void) { }"
      "- (id)i { return [super copy:self]; } @end");
  std::string functions, variables, macros, enums, names, words;
  for (const auto* f : objc_native::nodes<objc::ast::FunctionDef>(items))
    functions += (f->specifiers ? " +" : " ") + f->declarator->name;
  for (const auto* d : objc_native::nodes<objc::ast::Declaration>(items))
    for (const auto* v : d->declarators)
      variables +=
          " " +
          (v->declarator->nested ? v->declarator->nested : v->declarator)->name;
  for (const auto* m : objc_native::nodes<objc::ast::CallMacro>(items))
    macros += " " + m->name;
  for (const auto* e : objc_native::nodes<objc::ast::EnumType>(items))
    enums += (e->defined ? " +" : " ") + e->name;
  for (const auto* n : objc_native::nodes<objc::ast::Ident>(items))
    names += " " + n->name;
  for (const auto* p : objc_native::nodes<objc::ast::PropertyAttr>(items))
    words += " " + std::string(p->keyword) + std::string(p->getterName);
  CHECK(functions == " +f g +h");
  CHECK(variables == " Kind first Done a i j last");
  CHECK(macros == " __weak __strong");
  CHECK(enums == " +_Kind _Kind +E");
  CHECK(names == " A a super self");
  CHECK(words == " nonatomic direct nullable copy");
  // `(a)` is a type where an operand follows it, else a value.
  struct Shape {
    std::string_view expression;
    std::size_t casts, calls;
  };
  for (const auto& [expression, casts, calls] :
       {Shape{"(a)()", 0, 1}, Shape{"x = (a)()", 0, 1},
        Shape{"(void)(a)()", 1, 1}, Shape{"[(a)() foo]", 0, 1},
        Shape{"(a)(b)->x = 3", 0, 1}, Shape{"(a)(b)[1] = 3", 0, 1},
        Shape{"++(a) - b", 0, 0}, Shape{"--(a) * b", 0, 0},
        Shape{"sizeof (a)(b)", 0, 1}, Shape{"sizeof (a)()", 0, 1},
        Shape{"x = (a) && b", 0, 0}, Shape{"x = (a) - b", 1, 0},
        Shape{"x = (a)(b)", 1, 0}}) {
    const auto source = "void f(void) { " + std::string(expression) + "; }";
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, source, expression);
    CHECK(objc_native::nodes<objc::ast::CastExpr>(result).size() == casts);
    CHECK(objc_native::nodes<objc::ast::CallExpr>(result).size() == calls);
  }
  for (const auto* invalid :
       {"int if;", "int \\u0069f;", "enum E { }", "enum __strong { A };",
        "typedef enum __attribute__ { A } E;"}) {
    const auto bad = services.parser->parse(invalid, cursiv::kNoCancel);
    CHECK(!bad.accepted || bad.cst().recovered() || !bad.diagnostics.empty());
  }
}
}  // namespace objc_followup
