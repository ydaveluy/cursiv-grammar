#pragma once

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "golang/ast.hpp"

namespace port_audit_cases {

inline void run(const cursiv::Parser& parser) {
  using namespace golang;

  const auto file = [&](const cursiv::ParseResult& r) {
    CHECK(r.accepted && !r.cst().recovered() && r.diagnostics.empty() &&
          r.value);
    return cursiv::ast_cast<ast::SourceFile>(r.value);
  };
  for (const auto source :
       {"package for\n",
        "package p\nvar if = 1\n",
        "package p\ntype struct int\n",
        "package p\nvar _ = '\\'\n",
        "package p\nvar _ = '\\\"'\n",
        "package p\nvar _ = \"\\'\"\n",
        "package p\nvar _ = '\\400'\n",
        "package p\nvar _ = \"\\777\"\n",
        "package p\nvar _ = '\\uD800'\n",
        "package p\nvar _ = \"\\U00110000\"\n",
        "package p\nvar _ = 0x1._2p0\n",
        "package p\nvar _ = 0X._2P0i\n",
        "package p\nvar _ = 0x1.Foo\n",
        "package p\nvar _ = 0b1.foo\n",
        "package p\nvar _ = s[1::3]\n",
        "package p\nfunc f(){ for a,b,c := range xs {} }\n",
        "package p\nfunc f(){ for a,b,c = range xs {} }\n",
        "package p\nfunc f(){ if true\n {} }\n",
        "package p\nfunc f(){ if ready() /*\n*/ {} }\n",
        "package p\nfunc f(){ for range xs\n {} }\n",
        "package p\nfunc f(){ for\n ready()\n {} }\n",
        "package p\nfunc f(){ for i:=0; i<10; i++\n {} }\n"}) {
    const auto r = parser.parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  file(parser.parse("package p\nvar _, _, _ = 0x_1.p0, 0x.1_2p0, 0x_1.2_3p0i\n",
                    cursiv::kNoCancel));
  file(parser.parse("package p\nvar _, _ = 0x1 .foo, (0x1).foo\n",
                    cursiv::kNoCancel));
  file(parser.parse("package p\nvar _, _, _ = s[:], s[1:2], s[:2:3]\n",
                    cursiv::kNoCancel));
  file(
      parser.parse("package p\nfunc f(){ if\n ready() {}\n"
                   "for k,v := range xs {_,_=k,v}\n"
                   "for\n {}\nfor i:=0; i<10;\n {}\n"
                   "switch ready()\n {default:}\n}\n",
                   cursiv::kNoCancel));
  {
    const auto r = parser.parse(R"GO(package p
var runeValue = '\U0010FFFF'
var quote = '\''
var text = "\"\377\u00FF"
var returnValue = 1
)GO",
                                cursiv::kNoCancel);
    const auto* f = file(r);
    const auto* d = f && f->decls.size() == 4
                        ? cursiv::ast_cast<ast::VarDecl>(f->decls[2])
                        : nullptr;
    const auto* text =
        d && d->specs.size() == 1 && d->specs[0]->values.size() == 1
            ? cursiv::ast_cast<ast::StringLit>(d->specs[0]->values[0])
            : nullptr;
    CHECK(text && text->text == R"GO("\"\377\u00FF")GO");
  }
  {
    const auto r =
        parser.parse("\xEF\xBB\xBFpackage p\nvar value=1\n", cursiv::kNoCancel);
    const auto* f = file(r);
    const auto* d = f && f->decls.size() == 1
                        ? cursiv::ast_cast<ast::VarDecl>(f->decls[0])
                        : nullptr;
    CHECK(f && f->packageName == "p" && d && d->specs.size() == 1 &&
          d->specs[0]->names.size() == 1 && d->specs[0]->names[0] == "value");
  }
  {
    const auto r = parser.parse(
        "package p\ntype S struct { T; *pkg.T; G[int]; X,Y int }\n",
        cursiv::kNoCancel);
    const auto* f = file(r);
    const auto* d = f && f->decls.size() == 1
                        ? cursiv::ast_cast<ast::TypeDecl>(f->decls[0])
                        : nullptr;
    const auto* s = d && d->specs.size() == 1
                        ? cursiv::ast_cast<ast::StructType>(d->specs[0]->type)
                        : nullptr;
    CHECK(s && s->fields.size() == 4);
    if (s && s->fields.size() == 4) {
      for (unsigned i = 0; i < 3; ++i) {
        CHECK(s->fields[i]->embedded && s->fields[i]->names.empty() &&
              s->fields[i]->parent == s);
      }
      const auto* t = cursiv::ast_cast<ast::NamedType>(s->fields[1]->type);
      const auto* generic =
          cursiv::ast_cast<ast::NamedType>(s->fields[2]->type);
      CHECK(s->fields[1]->embeddedPointer && t && t->pkg == "pkg" &&
            t->name == "T" && generic && generic->name == "G" &&
            generic->typeArgs.size() == 1 && !s->fields[3]->embedded &&
            s->fields[3]->names.size() == 2);
    }
  }
  {
    const auto r = parser.parse(
        "package p\nfunc f(){make:=g;make(1);new:=g;new(2);nil:=g;nil();_ = "
        "nil}\n",
        cursiv::kNoCancel);
    const auto* f = file(r);
    const auto* fn = f && f->decls.size() == 1
                         ? cursiv::ast_cast<ast::FuncDecl>(f->decls[0])
                         : nullptr;
    const auto* b = fn ? fn->body : nullptr;
    CHECK(b && b->stmts.size() == 7);
    if (b && b->stmts.size() == 7) {
      const char* names[] = {"make", "new", "nil"};
      for (unsigned i = 0; i < 3; ++i) {
        const auto* d = cursiv::ast_cast<ast::ShortVarDecl>(b->stmts[2 * i]);
        const auto* e = cursiv::ast_cast<ast::ExprStmt>(b->stmts[2 * i + 1]);
        const auto* call =
            e ? cursiv::ast_cast<ast::CallExpr>(e->value) : nullptr;
        const auto* name =
            call ? cursiv::ast_cast<ast::Ident>(call->callee) : nullptr;
        CHECK(d && d->names.size() == 1 && d->names[0] == names[i] && name &&
              name->name == names[i] && name->parent == call);
      }
      const auto* assign = cursiv::ast_cast<ast::AssignStmt>(b->stmts[6]);
      const auto* name = assign && assign->rhs.size() == 1
                             ? cursiv::ast_cast<ast::Ident>(assign->rhs[0])
                             : nullptr;
      CHECK(name && name->name == "nil");
    }
  }
  {
    const auto r = parser.parse("package p\nvar _ = interface{M()}.M\n",
                                cursiv::kNoCancel);
    const auto* f = file(r);
    const auto* d = f && f->decls.size() == 1
                        ? cursiv::ast_cast<ast::VarDecl>(f->decls[0])
                        : nullptr;
    const auto* value =
        d && d->specs.size() == 1 && d->specs[0]->values.size() == 1
            ? cursiv::ast_cast<ast::MethodExpr>(d->specs[0]->values[0])
            : nullptr;
    const auto* type =
        value ? cursiv::ast_cast<ast::InterfaceType>(value->type) : nullptr;
    CHECK(value && value->method == "M" && type && type->methods.size() == 1 &&
          type->methods[0]->name == "M" && type->parent == value);
  }
  {
    const auto r = parser.parse(
        "package p\nfunc f(x any){switch x.(type){case nil,int,nil:}}\n",
        cursiv::kNoCancel);
    const auto* f = file(r);
    const auto* fn = f && f->decls.size() == 1
                         ? cursiv::ast_cast<ast::FuncDecl>(f->decls[0])
                         : nullptr;
    const auto* b = fn ? fn->body : nullptr;
    const auto* sw = b && b->stmts.size() == 1
                         ? cursiv::ast_cast<ast::TypeSwitchStmt>(b->stmts[0])
                         : nullptr;
    const auto* c = sw && sw->cases.size() == 1 ? sw->cases[0] : nullptr;
    CHECK(c && c->types.size() == 3);
    if (c && c->types.size() == 3) {
      const char* names[] = {"nil", "int", "nil"};
      for (unsigned i = 0; i < 3; ++i) {
        const auto* t = cursiv::ast_cast<ast::NamedType>(c->types[i]);
        CHECK(t && t->name == names[i] && t->parent == c);
      }
    }
  }
}

}  // namespace port_audit_cases
