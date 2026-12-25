#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "wren/CoreServices.hpp"
#include "wren/ast.hpp"
namespace wren_audit {
template <class T>
const T* as(const cursiv::AstNode* n) {
  return n && n->type == &cursiv::kAstTypeTag<T> ? static_cast<const T*>(n)
                                                 : nullptr;
}
inline void modern_cases() {
  namespace ast = wren::ast;
  auto language = cursiv::createLanguage<wren::WrenCoreServices,
                                         wren::WrenSharedCoreServices,
                                         wren::install_core_module>();
  const auto& parser = *language.language.parser;

  constexpr std::string_view valid[] = {
      R"WREN()WREN",
      R"WREN(// hi
/* nested /* inner */ outer */
)WREN",
      R"WREN(var x = 0012
)WREN",
      R"WREN(var s = """inline text"""
)WREN",
      R"WREN(var s = """  
  hi
  """
)WREN",
      R"WREN(var s = "first
second"
)WREN",
      R"WREN(var s = "\% \a \e \v \x41 \u03bb \U0001f600"
)WREN",
      R"WREN(var s = "a %(1 + 2) b"
)WREN",
      R"WREN(var s = "%( {"a": 1}["a"] )"
)WREN",
      R"WREN(var s = "%(1 /* ) */ + 2)"
)WREN",
      R"WREN(var a = 0
var xs = [a = 2]
)WREN",
      R"WREN(var a = 0
var b = true ? (a = 1) : (a = 2)
)WREN",
      R"WREN(class C {
 m() {
  return
  42
 }
}
)WREN",
      R"WREN(var f = Fn.new { 1 }
f
(2)
)WREN",
      R"WREN(var a = 1
-2
)WREN",
      R"WREN(var x = 1 +
 2
)WREN",
      R"WREN(var xs = [1, 2,]
var m = {"a": 1,}
)WREN",
      R"WREN(class Base {}
class T is [Base][0] {}
)WREN",
      R"WREN(class A {
 foreign value=(x)
 foreign [i]
 foreign [i]=(x)
 foreign +(x)
}
)WREN",
      R"WREN(var f = Fn.new {
 class X {}
 return X
}
)WREN",
      R"WREN(#!/usr/bin/wren
var x = 1
)WREN",
      R"WREN(var f = Fn.new { |a, b| a + b }
)WREN",
      R"WREN(import "mod" for A as B, C, D
)WREN",
      R"WREN(#!doc(author="a", version=2,)
class C {}
)WREN",
      R"WREN(if (true) System.print(1)
)WREN",
      R"WREN(var a = true
var b = false
var c = null
)WREN",
      R"WREN(var a = 0
var b = 0
a = b = 2
)WREN",
      R"WREN(class Factory {
 static make(f) { Object }
}
class T is Factory.make { Object } {}
)WREN",
      R"WREN(class F {
 foreign construct new()
}
)WREN",
      R"WREN(class C {
 f(
 a,
 b) { a + b }
}
)WREN",
  };
  for (auto source : valid) {
    auto r = cursiv::test::expectCleanParse(parser, source, source);
    CHECK(as<ast::Script>(r.value));
  }
  auto value = [](const cursiv::ParseResult& r,
                  std::size_t i = 0) -> const ast::Expr* {
    auto root = as<ast::Script>(r.value);
    auto e = root && root->statements.size() > i
                 ? as<ast::ExprStat>(root->statements[i])
                 : nullptr;
    auto a = e ? as<ast::AssignStat>(e->expr) : nullptr;
    return a ? a->value : e ? e->expr : nullptr;
  };
  auto text = [](const ast::StringExpr* s) -> const ast::StringText* {
    return s && s->parts.size() == 1 ? as<ast::StringText>(s->parts[0])
                                     : nullptr;
  };
  {
    auto r = cursiv::test::expectCleanParse(
        parser,
        "var a = 1 + /* comment */\n 2\nvar b = 1 is // comment\n Num\n");
    auto add = as<ast::BinaryExpr>(value(r));
    auto type = as<ast::BinaryExpr>(value(r, 1));

    CHECK(add && add->op == "+" && type && type->op == "is");
  }
  {
    auto r = parser.parse("", cursiv::kNoCancel);
    auto root = as<ast::Script>(r.value);
    CHECK(root && root->statements.empty());
  }
  {
    auto r = parser.parse("var x = 0012\n", cursiv::kNoCancel);
    auto root = as<ast::Script>(r.value);
    auto n = as<ast::NumExpr>(value(r));
    CHECK(root && root->statements.size() == 1 && n && n->text == "0012");
  }
  {
    auto r = parser.parse("var a = 1\n-2\n", cursiv::kNoCancel);
    auto root = as<ast::Script>(r.value);
    auto n = as<ast::NumExpr>(value(r));
    auto u = as<ast::UnaryExpr>(value(r, 1));
    CHECK(root && root->statements.size() == 2 && n && n->text == "1" && u &&
          u->op == "-");
    CHECK(u && u->operand && u->operand->parent == u);
  }
  {
    auto r = parser.parse("var f = Fn.new { 1 }\nf\n(2)\n", cursiv::kNoCancel);
    auto root = as<ast::Script>(r.value);
    CHECK(root && root->statements.size() == 3 &&
          as<ast::NameExpr>(value(r, 1)) && as<ast::ParenExpr>(value(r, 2)));
  }
  {
    auto r = parser.parse("class C {\n m() {\n return\n 42\n }\n}\n",
                          cursiv::kNoCancel);
    auto root = as<ast::Script>(r.value);
    auto c = root && root->statements.size() == 1
                 ? as<ast::ClassDef>(root->statements[0])
                 : nullptr;
    auto m = c && c->members.size() == 1 ? as<ast::MethodDef>(c->members[0])
                                         : nullptr;
    auto ret = m && m->body && m->body->statements.size() == 2
                   ? as<ast::ReturnStat>(m->body->statements[0])
                   : nullptr;
    CHECK(ret && !ret->value && !m->body->expressionBody);
    CHECK(ret && ret->parent == m->body && m->body->parent == m &&
          m->parent == c);
  }
  {
    auto r = parser.parse("var a = 0\nvar xs = [a = 2]\n", cursiv::kNoCancel);
    auto list = as<ast::ListExpr>(value(r, 1));
    auto a = list && list->items.size() == 1
                 ? as<ast::AssignStat>(list->items[0])
                 : nullptr;
    CHECK(a && !a->isVar && a->op == "=" && as<ast::NameExpr>(a->target) &&
          as<ast::NumExpr>(a->value));
    CHECK(a && a->parent == list && a->target->parent == a &&
          a->value->parent == a);
  }
  {
    auto r = parser.parse(R"WREN(var s = "a %(1 + 2) b"
)WREN",
                          cursiv::kNoCancel);
    auto s = as<ast::StringExpr>(value(r));
    auto i = s && s->parts.size() == 3
                 ? as<ast::StringInterpolation>(s->parts[1])
                 : nullptr;
    auto b = i ? as<ast::BinaryExpr>(i->expression) : nullptr;
    auto first =
        s && s->parts.size() == 3 ? as<ast::StringText>(s->parts[0]) : nullptr;
    auto last =
        s && s->parts.size() == 3 ? as<ast::StringText>(s->parts[2]) : nullptr;
    auto left = b ? as<ast::NumExpr>(b->left) : nullptr;
    auto right = b ? as<ast::NumExpr>(b->right) : nullptr;
    CHECK(s && !s->raw && first && first->value == "a " && last &&
          last->value == " b");
    CHECK(b && b->op == "+" && left && left->text == "1" && right &&
          right->text == "2");
    CHECK(b && b->parent == i && i->parent == s && s->parts[0]->parent == s);
  }
  {
    auto r = parser.parse(R"WREN(var s = "%(1 /* ) */ + 2)"
)WREN",
                          cursiv::kNoCancel);
    auto s = as<ast::StringExpr>(value(r));
    auto i = s && s->parts.size() == 1
                 ? as<ast::StringInterpolation>(s->parts[0])
                 : nullptr;
    CHECK(i && as<ast::BinaryExpr>(i->expression));
  }
  {
    auto r = parser.parse(R"WREN(var s = """  
  hi
  """
)WREN",
                          cursiv::kNoCancel);
    auto s = as<ast::StringExpr>(value(r));
    auto t = text(s);
    CHECK(s && s->raw && t && t->value == "  hi" && t->parent == s);
  }
  {
    auto r = parser.parse(R"WREN(var s = "\% \a \e \v \x41 \u03bb \U0001f600"
)WREN",
                          cursiv::kNoCancel);
    auto t = text(as<ast::StringExpr>(value(r)));
    CHECK(t && t->value == "% \a \33 \v A λ 😀");
  }
  {
    auto r = parser.parse("class Base {}\nclass T is [Base][0] {}\n",
                          cursiv::kNoCancel);
    auto root = as<ast::Script>(r.value);
    auto c = root && root->statements.size() == 2
                 ? as<ast::ClassDef>(root->statements[1])
                 : nullptr;
    auto i = c ? as<ast::IndexExpr>(c->superclass) : nullptr;
    CHECK(c && c->name == "T" && i && as<ast::ListExpr>(i->object) &&
          i->indices.size() == 1);
    CHECK(i && i->parent == c && i->object->parent == i);
  }
  {
    auto r = parser.parse("var f = Fn.new {\n class X {}\n return X\n}\n",
                          cursiv::kNoCancel);
    auto call = as<ast::BlockCallExpr>(value(r));
    auto b = call ? call->block : nullptr;
    auto c = b && b->statements.size() == 2
                 ? as<ast::ClassDef>(b->statements[0])
                 : nullptr;
    CHECK(c && c->name == "X" && c->parent == b && b->parent == call);
  }
  {
    auto r = parser.parse(R"WREN(var s = """inline text"""
)WREN",
                          cursiv::kNoCancel);
    auto v = as<ast::StringExpr>(value(r));
    auto t = text(v);
    CHECK(v && v->raw && t && t->value == "inline text");
  }
  {
    auto r = parser.parse(R"WREN(var s = "first
second"
)WREN",
                          cursiv::kNoCancel);
    auto t = text(as<ast::StringExpr>(value(r)));
    CHECK(t && t->value == "first\nsecond");
  }
  {
    auto r = parser.parse(R"WREN(var s = "%( {"a": 1}["a"] )"
)WREN",
                          cursiv::kNoCancel);
    auto v = as<ast::StringExpr>(value(r));
    auto i = v && v->parts.size() == 1
                 ? as<ast::StringInterpolation>(v->parts[0])
                 : nullptr;
    auto index = i ? as<ast::IndexExpr>(i->expression) : nullptr;
    auto map = index ? as<ast::MapExpr>(index->object) : nullptr;
    auto entry = map && map->entries.size() == 1 ? map->entries[0] : nullptr;
    auto key = entry ? text(as<ast::StringExpr>(entry->key)) : nullptr;
    auto number = entry ? as<ast::NumExpr>(entry->value) : nullptr;
    auto subscript = index && index->indices.size() == 1
                         ? text(as<ast::StringExpr>(index->indices[0]))
                         : nullptr;
    CHECK(key && key->value == "a" && number && number->text == "1" &&
          subscript && subscript->value == "a");
    CHECK(entry && entry->parent == map && entry->key->parent == entry &&
          map->parent == index && index->parent == i);
  }
  {
    auto r = parser.parse("class F {\n foreign construct new()\n}\n",
                          cursiv::kNoCancel);
    auto root = as<ast::Script>(r.value);
    auto c = root && root->statements.size() == 1
                 ? as<ast::ClassDef>(root->statements[0])
                 : nullptr;
    auto ctor = c && c->members.size() == 1
                    ? as<ast::ConstructorDef>(c->members[0])
                    : nullptr;
    CHECK(ctor && ctor->isForeign && ctor->name == "new" && !ctor->body &&
          ctor->params.empty() && ctor->parent == c);
  }
  {
    auto r = parser.parse("class C {\n f(\n a,\n b) { a + b }\n}\n",
                          cursiv::kNoCancel);
    auto root = as<ast::Script>(r.value);
    auto c = root && root->statements.size() == 1
                 ? as<ast::ClassDef>(root->statements[0])
                 : nullptr;
    auto m = c && c->members.size() == 1 ? as<ast::MethodDef>(c->members[0])
                                         : nullptr;
    CHECK(m && m->name == "f" && m->params.size() == 2 && m->params[0] == "a" &&
          m->params[1] == "b" && m->body && m->body->expressionBody);
  }
  auto validate = [&](std::string source, std::string_view code,
                      unsigned expected) {
    cursiv::Document d(cursiv::TextDocument::create(
        "file:///audit.wren", "wren", 0, std::move(source)));
    d.language = &language.language;
    d.parseResult = parser.parse(d.textDocument().getText(), cursiv::kNoCancel);
    CHECK(d.parseResult.accepted && !d.parseRecovered());
    if (d.parseResult.value) d.parseResult.value->parent = &d;
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            d, cursiv::kNoCancel);
    unsigned count = 0;
    for (const auto& v : diagnostics)
      if (v.code && v.code->isString() && v.code->string() == code) ++count;
    CHECK(count == expected);
  };
  validate("class A {\n foreign m()\n}\n", "wren.body", 0);
  validate("class A {\n m()\n}\n", "wren.body", 1);
  validate("class A {\n foreign m() {}\n}\n", "wren.body", 1);
  validate("class A {\n static construct new() {}\n}\n", "wren.constructor", 1);
  validate("class A {\n m(x, x) { x }\n}\n", "wren.parameters", 1);
  validate("1 = 2\n", "wren.assignment", 1);
}
}  // namespace wren_audit
