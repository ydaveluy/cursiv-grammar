#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "v/ast.hpp"
#include "v/generated/V/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = v::generated::V::createParser();

  namespace ast = v::ast;
  auto r = cursiv::test::expectCleanParse(
      *parser,
      "enum Color {\nred\nblue\n}\nfn main() {\nx := foo() or { return "
      "}\nmatch x {\n.red { return }\nelse { return }\n}\n}\n");

  auto* d = as<ast::SourceFile>(r.value);
  auto* e = d && !d->decls.empty() ? as<ast::EnumDecl>(d->decls[0]) : nullptr;
  CHECK(e && e->members.size() == 2 && e->members[1]->name == "blue");
  auto* f =
      d && d->decls.size() == 2 ? as<ast::FunctionDecl>(d->decls[1]) : nullptr;
  auto* var = f && f->body && !f->body->stmts.empty()
                  ? as<ast::VarDecl>(f->body->stmts[0])
                  : nullptr;
  auto* handler =
      var && !var->values.empty() ? as<ast::OrExpr>(var->values[0]) : nullptr;
  auto* matchStmt = f && f->body && f->body->stmts.size() == 2
                        ? as<ast::ExprStmt>(f->body->stmts[1])
                        : nullptr;
  auto* match = matchStmt ? as<ast::MatchExpr>(matchStmt->value) : nullptr;
  CHECK(handler && handler->handler && handler->handler->stmts.size() == 1 &&
        match && match->arms.size() == 2 && match->arms[1]->isElse);

  auto calls = cursiv::test::expectCleanParse(
      *parser,
      "import math.vec { Vec2, vec2 }\ntype Sum = int | Vec2[int]\n"
      "fn f(mut a []int) !(int, int) {\ndefer {\ng(mut a)\n}\nh(a[1..], "
      "a#[..2], w: 1\nv: $env('V'))\n}\nfn k() ! {}\nfn p() ?&io.File {}\n"
      "mut b := []\nb = []\n");
  auto* file = as<ast::SourceFile>(calls.value);
  CHECK(file && file->imports.size() == 1 &&
        file->imports[0]->symbols.size() == 2 && file->decls.size() == 6);
  int slices = 0, muts = 0, fields = 0, options = 0, comptime = 0;
  for (auto* node : calls.nodes()) {
    if (const auto* sum = cursiv::ast_cast<ast::TypeDecl>(node))
      CHECK(sum->variants.size() == 2);
    if (const auto* index = cursiv::ast_cast<ast::IndexExpr>(node))
      if (const auto* range = cursiv::ast_cast<ast::RangeExpr>(index->index))
        slices += (range->low != nullptr) != (range->high != nullptr) &&
                  index->isGated == !range->low;
    if (const auto* prefix = cursiv::ast_cast<ast::PrefixExpr>(node))
      muts += prefix->op == "mut";
    if (cursiv::ast_cast<ast::FieldArgument>(node)) ++fields;
    if (const auto* option = cursiv::ast_cast<ast::OptionType>(node)) {
      ++options;
      CHECK(option->isResult == !option->element);
    }
    if (const auto* result = cursiv::ast_cast<ast::Result_>(node))
      CHECK(result->isParams == (result->marker == "!"));
    if (const auto* call = cursiv::ast_cast<ast::CallExpr>(node))
      if (const auto* name = cursiv::ast_cast<ast::Ident>(call->callee))
        comptime += name->name == "$env" && call->args.size() == 1;
  }
  CHECK(slices == 2 && muts == 1 && fields == 2 && options == 2 &&
        comptime == 1);

  // Parameters without a name, a name before `.`, and the headers of `for`.
  const auto headers = cursiv::test::expectCleanParse(
      *parser,
      "fn g(a int, []string, b.C)\nfn main() {\na := geo.Point{x: b.y}\n"
      "c := geo.origin\nfor i, p in geo.points { p.draw() }\n"
      "for c.next in a {}\nfor (c) in a {}\nfor n < c.max {}\n"
      "for i := 0; i in a; i++ {}\n}\n");
  const auto* source = as<ast::SourceFile>(headers.value);
  const auto* bare = source && source->decls.size() == 2
                         ? as<ast::FunctionDecl>(source->decls[0])
                         : nullptr;
  CHECK(bare && !bare->body && bare->signature->params.size() == 3 &&
        bare->signature->params[0]->names.size() == 1 &&
        bare->signature->params[1]->names.empty() &&
        bare->signature->params[2]->names.empty());
  std::string kinds;
  for (auto* node : headers.nodes()) {
    if (const auto* literal = cursiv::ast_cast<ast::CompositeLit>(node)) {
      const auto* type = cursiv::ast_cast<ast::QualifiedType>(literal->type);
      CHECK(type && type->pkg == "geo" && type->name == "Point");
    }
    if (const auto* decl = cursiv::ast_cast<ast::VarDecl>(node))
      if (decl->names[0] == "c")
        CHECK(cursiv::ast_cast<ast::SelectorExpr>(decl->values[0]));
    if (const auto* loop = cursiv::ast_cast<ast::ForStmt>(node)) {
      const auto* cond = cursiv::ast_cast<ast::BinaryExpr>(loop->cond);
      kinds += std::to_string(loop->inTargets.size());
      kinds += cond ? cond->op : "";
      kinds += loop->isForClause ? "; " : " ";
    }
  }
  CHECK(kinds == "2 0in 0in 0< 0in; ");

  // The right side of `in` may be a range.
  const auto ranges = cursiv::test::expectCleanParse(
      *parser,
      "fn main() {\nfor a[0] in 0 .. 3 {}\nfor i in a in 0 .. 3 {}\n"
      "b := c !in 0 .. n - 1 && d\ne := f[g in 0 .. 3]\n}\n");
  int members = 0;
  for (auto* node : ranges.nodes())
    if (const auto* binary = cursiv::ast_cast<ast::BinaryExpr>(node))
      members += (binary->op == "in" || binary->op == "!in") &&
                 cursiv::ast_cast<ast::RangeExpr>(binary->right);
  CHECK(members == 4);

  // A compile-time `if`, a call V does not know, fields in a short
  // interpolation, a type that is both option and result, `...` in a slice,
  // two headers of `for`, a body after a parameter without a name, and ranges
  // out of place.
  for (const auto source :
       {"fn f() {\n$if (linux)\n{\ng()\n}\n}\n", "fn f() {\na := $foo(1)\n}\n",
        "fn f() {\na := \"$g(b: 1)\"\n}\n", "fn f() ?!int {\nreturn 1\n}\n",
        "fn f() {\na := b[1...3]\n}\n", "fn f() {\nfor a.b, c in d {}\n}\n",
        "fn f() {\nfor a in b; c; d {}\n}\n", "fn f(int) {}\n",
        "fn f() {\na := 0 .. 3\n}\n", "fn f() {\na := b in 0 ...3\n}\n",
        "fn f() {\na := b[c in 0 ..]\n}\n"}) {
    const auto result = parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || !result.diagnostics.empty());
  }
}
}  // namespace audit_regressions
