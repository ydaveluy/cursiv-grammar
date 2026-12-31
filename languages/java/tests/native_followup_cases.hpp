#pragma once
#include <string>
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "java/ast.hpp"
namespace java_native_followup {
template <class Language>
bool run(const Language& language) {
  namespace a = java::ast;
  bool ok = true;

  constexpr std::string_view source =
      R"java(@java.lang.annotation.Target({java.lang.annotation.ElementType.TYPE_USE,
    java.lang.annotation.ElementType.PARAMETER, java.lang.annotation.ElementType.CONSTRUCTOR,
    java.lang.annotation.ElementType.LOCAL_VARIABLE}) @interface A {}
record R(int x) { @A R {} }
class when {}
class €Euro {
  int á; int $value; int ＿fullwidth;
  pkg.var.C c; pkg.record.C d;
  Object f = (@A final String xs[]) -> xs.length;
  Object g = (String @A ... ys) -> ys.length;
  Object arrayFactory = int[]::new;
  Object method = list.get(0)::<Byte>with;
  void each(String[] values) { for (@A final String x : values) {} }
  boolean match(Object o) { return o instanceof R(var x); }
  void yield() {} void qualified() { this.yield(); }
}
)java";
  const auto result =
      cursiv::test::expectCleanParse(*language.language.parser, source);
  const auto* root = result.template valueAs<a::CompilationUnit>();
  CHECK(root);

  bool euro = false, combining = false, contextual = false, prefix = false;
  bool arrayFactory = false, method = false;
  bool lambda = false, varargs = false, compact = false, each = false,
       pattern = false;
  for (const auto* node : result.nodes()) {
    if (const auto* p = cursiv::ast_cast<a::ClassDecl>(node)) {
      euro |= p->name == "€Euro";
      contextual |= p->name == "when";
    }
    if (const auto* p = cursiv::ast_cast<a::VarDeclarator>(node))
      combining |= p->name == "á";
    if (const auto* p = cursiv::ast_cast<a::MethodRefExpr>(node)) {
      arrayFactory |= p->name == "new" && !p->target &&
                      cursiv::ast_cast<a::ArrayTypeRef>(p->typeTarget);
      method |= p->name == "with" && !p->typeTarget &&
                cursiv::ast_cast<a::CallExpr>(p->target) &&
                p->typeArguments.size() == 1 &&
                cursiv::ast_cast<a::TypeArgType>(p->typeArguments[0]);
    }
    if (const auto* p = cursiv::ast_cast<a::ClassTypeRef>(node))
      prefix |= p->name == "C" && p->qualifier && p->qualifier->name == "var";
    if (const auto* p = cursiv::ast_cast<a::LambdaParam>(node)) {
      lambda |= p->name == "xs" && p->annotations.size() == 1 &&
                p->modifiers.size() == 1 && p->extraDims.size() == 1 &&
                p->extraDims[0]->parent == p;
      varargs |= p->name == "ys" && p->varargs &&
                 p->varargsAnnotations.size() == 1 &&
                 p->varargsAnnotations[0]->parent == p;
    }
    if (const auto* p = cursiv::ast_cast<a::CompactConstructorDecl>(node))
      compact |= p->annotations.size() == 1 && p->annotations[0]->parent == p;
    if (const auto* p = cursiv::ast_cast<a::ForEachStmt>(node))
      each |= p->annotations.size() == 1 && p->modifiers.size() == 1 &&
              p->name == "x";
    if (const auto* p = cursiv::ast_cast<a::TypePattern>(node))
      pattern |= p->isVar && !p->type && p->declarators.size() == 1 &&
                 p->declarators[0]->name == "x" && !p->declarators[0]->init &&
                 p->declarators[0]->parent == p &&
                 cursiv::ast_cast<a::RecordPattern>(p->parent);
  }
  CHECK(euro && combining && contextual && prefix);
  CHECK(arrayFactory && method);
  CHECK(lambda && varargs && compact && each && pattern);
  if (root && !result.cst().recovered()) {
    std::unordered_set<const cursiv::AstNode*> seen;
    bool owned = true;
    auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;
        return;
      }
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            owned &= child.parent == &node &&
                     result.cst().contains(node.cstNodeId, child.cstNodeId);
            self(self, child);
          });
    };
    walk(walk, *root);
    CHECK(owned && seen.size() == result.nodes().size());
  }
  for (const auto bad :
       {"class 😀 {}", "class \u00a0T {}", "class int {}",
        "class T { int null; }", "class T { int _; }", "class record {}",
        "class var {}", "class sealed {}", "class T { char c = '😀'; }",
        "class T { String s = \"\"\"\n\\q\n\"\"\"; }",
        "class T { boolean f(Object o) { return o instanceof String x = null; "
        "} }",
        "class T { boolean f(Object o) { return o instanceof String x,y; } "
        "}"}) {
    const auto r = language.language.parser->parse(bad, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  struct Invalid {
    const char* source;
    const char* code;
  };
  for (const auto& c :
       {Invalid{"class T { void f(String... xs, int y) {} }",
                "java.varargs-last"},
        Invalid{"class T { T(String... xs, int y) {} }", "java.varargs-last"},
        Invalid{"class T { Object f = (String... xs, int y) -> y; }",
                "java.varargs-last"},
        Invalid{"class T { Object f = (var x, String y) -> y; }",
                "java.lambda-parameter-kind"},
        Invalid{"class T { void f() { yield(); } }", "java.yield-call"},
        Invalid{
            "class T { boolean f(Object o) { return o instanceof var x; } }",
            "java.pattern-var"},
        Invalid{
            "class T { boolean f(Object o) { return o instanceof int x; } }",
            "java.pattern-reference"}}) {
    const auto validation =
        cursiv::test::validationHelper(language.language, c.source);
    CHECK(validation.document->parseResult.accepted &&
          !validation.document->parseResult.cst().recovered() &&
          validation.diagnostics.size() == 1 &&
          validation.diagnostics[0].code == c.code);
  }
  // A type with arguments, then a name: a declaration, not two comparisons.
  const auto locals = cursiv::test::expectCleanParse(
      *language.language.parser,
      "class T { void f() { List<String> x; a.b<C> y; } "
      "void g() { ArrayList<Integer>myList; } }");
  int declared = 0;
  for (const auto* node : locals.nodes())
    declared += cursiv::ast_cast<a::LocalVarDecl>(node) != nullptr;
  CHECK(declared == 3);
  // A type then a name after `case` is a pattern.
  const auto patterns = cursiv::test::expectCleanParse(
      *language.language.parser,
      "class T { void f(Object o) { switch (o) { case Box<String> b -> g(); "
      "case A a when a.x > 0 -> g(); case ONE, TWO -> g(); default -> g(); } "
      "switch (o) { case Box<String> b: g(); case 1: g(); } } }");
  int typed = 0, named = 0, constants = 0;
  for (const auto* node : patterns.nodes()) {
    typed += cursiv::ast_cast<a::TypePattern>(node) != nullptr;
    if (const auto* label = cursiv::ast_cast<a::CaseLabel>(node))
      named += label->patternName == "b";
    if (const auto* rule = cursiv::ast_cast<a::ExprCaseRule>(node))
      constants += rule->values.size();
  }
  CHECK(typed + named == 3);
  CHECK(constants == 2);
  const auto valid =
      cursiv::test::validationHelper(language.language, std::string(source));
  CHECK(valid.diagnostics.empty());
  return ok;
}
}  // namespace java_native_followup
