#pragma once

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "typescript/ast.hpp"
namespace typescript_native_followup {
namespace ast = typescript::ast;
template <class T>
const T* as(const cursiv::AstNode* n) {
  return cursiv::ast_cast<T>(n);
}
inline void run(const cursiv::Parser& parser) {
  for (const auto source :
       {"type T=A..B;", "type T=typeof A..B;", "namespace A..B {}",
        "import * from \"mod\";", "type T = unique number;",
        "type T = unique 1;", "type T = unique;", "new a?.b();", "new a?.[b];",
        "new a?.();", "import type \"m\";", "import defer {x} from \"m\";",
        "import defer * from \"m\";"}) {
    const auto r = parser.parse(source, cursiv::kNoCancel);
    CHECK(!r.accepted || r.cst().recovered() || !r.diagnostics.empty());
  }
  {
    const char* source =
        "import defer * as lazy from \"m\"; import defer from \"n\"; "
        "new A()?.b(); new (a?.b)();";
    const auto r = cursiv::test::expectCleanParse(parser, source);
    const auto* root = r.valueAs<ast::Program>();
    const auto* deferred = root && root->body.size() == 4
                               ? as<ast::ImportStmt>(root->body[0])
                               : nullptr;
    const auto* ordinary =
        deferred ? as<ast::ImportStmt>(root->body[1]) : nullptr;
    CHECK(deferred && deferred->isDeferred &&
          deferred->specifiers.size() == 1 &&
          deferred->specifiers[0]->isNamespace &&
          deferred->specifiers[0]->local == "lazy" && ordinary &&
          !ordinary->isDeferred && ordinary->specifiers.size() == 1 &&
          ordinary->specifiers[0]->local == "defer");
  }
  {
    const char* source =
        "type Plain = symbol; declare const x: unique symbol; const unique = "
        "1;";
    const auto r = cursiv::test::expectCleanParse(parser, source);
    std::size_t symbols = 0;
    std::size_t uniqueSymbols = 0;
    for (const auto* node : r.nodes())
      if (const auto* type = as<ast::PredefinedType>(node);
          type && type->name == "symbol") {
        ++symbols;
        uniqueSymbols += type->unique;
      }
    CHECK(symbols == 2 && uniqueSymbols == 1);
  }
  {
    const char* source =
        "type T=| A extends B ? C : D; type U=& A extends B ? C : D;";
    const auto r = cursiv::test::expectCleanParse(parser, source);
    const auto* root = r.valueAs<ast::Program>();
    CHECK(root && root->body.size() == 2);
    if (root && root->body.size() == 2) {
      for (const auto* n : root->body) {
        const auto* a = as<ast::TypeAliasDecl>(n);
        const auto* t = a ? as<ast::ConditionalType>(a->type) : nullptr;
        CHECK(t && t->checkType && t->extendsType && t->trueType &&
              t->falseType);
      }
    }
  }
  {
    const char* source =
        "const a=f<T>(); const b=obj.method<U>(); const c=(f)<V>(); const "
        "d=f?.<X>(); const e=a?.3:0;";
    const auto r = cursiv::test::expectCleanParse(parser, source);
    const auto* root = r.valueAs<ast::Program>();
    CHECK(root && root->body.size() == 5);
    if (root && root->body.size() == 5) {
      for (std::size_t i = 0; i < 4; ++i) {
        const auto* v = as<ast::VarDecl>(root->body[i]);
        const auto* c = v && v->declarations.size() == 1
                            ? as<ast::CallExpr>(v->declarations[0]->init)
                            : nullptr;
        CHECK(c && c->callee && c->typeArgs.size() == 1 &&
              c->optional == (i == 3));
      }
      const auto* v = as<ast::VarDecl>(root->body[4]);
      const auto* c = v && v->declarations.size() == 1
                          ? as<ast::ConditionalExpr>(v->declarations[0]->init)
                          : nullptr;
      const auto* n = c ? as<ast::NumberLit>(c->consequent) : nullptr;
      CHECK(n && n->text == ".3");
    }
  }
  {
    const char* source =
        "export default function(){return 1;} export default class{x=1;}";
    const auto r = cursiv::test::expectCleanParse(parser, source);
    const auto* root = r.valueAs<ast::Program>();
    const auto* f = root && root->body.size() == 2
                        ? as<ast::ExportStmt>(root->body[0])
                        : nullptr;
    const auto* c = root && root->body.size() == 2
                        ? as<ast::ExportStmt>(root->body[1])
                        : nullptr;
    CHECK(f && f->isDefault && !f->defaultExpr &&
          as<ast::FunctionDecl>(f->declaration) && c && c->isDefault &&
          !c->defaultExpr && as<ast::ClassDecl>(c->declaration));
  }
  {
    const char* source =
        "import Foo from \"m\"; import Bar,{A as B} from \"n\"; import * as M "
        "from \"p\";";
    const auto r = cursiv::test::expectCleanParse(parser, source);
    const auto* root = r.valueAs<ast::Program>();
    const auto* a = root && root->body.size() == 3
                        ? as<ast::ImportStmt>(root->body[0])
                        : nullptr;
    const auto* b = root && root->body.size() == 3
                        ? as<ast::ImportStmt>(root->body[1])
                        : nullptr;
    const auto* c = root && root->body.size() == 3
                        ? as<ast::ImportStmt>(root->body[2])
                        : nullptr;
    CHECK(a && a->specifiers.size() == 1 && a->specifiers[0]->local == "Foo" &&
          !a->specifiers[0]->isNamespace && b && b->specifiers.size() == 2 &&
          b->specifiers[1]->imported == "A" && b->specifiers[1]->local == "B" &&
          c && c->specifiers.size() == 1 && c->specifiers[0]->isNamespace &&
          c->specifiers[0]->local == "M");
  }
  {
    const char* source =
        "const x=a\n!b; const y=async\nz=>z; class C { #foo; "
        "has(obj:any){return #foo in obj;} }";
    const auto r = cursiv::test::expectCleanParse(parser, source);
    bool privateId = false, arrow = false, nonnull = false;
    for (const auto* n : r.nodes()) {
      if (const auto* id = as<ast::Ident>(n)) privateId |= id->name == "#foo";
      if (const auto* f = as<ast::ArrowFunctionExpr>(n)) arrow |= !f->isAsync;
      nonnull |= as<ast::NonNullExpr>(n) != nullptr;
    }
    CHECK(privateId && arrow && !nonnull);
  }
  {
    const char* source = "type T={+ readonly [K in keyof X] - ?: X[K]};";
    const auto r = cursiv::test::expectCleanParse(parser, source);
    const auto* root = r.valueAs<ast::Program>();
    const auto* a = root && root->body.size() == 1
                        ? as<ast::TypeAliasDecl>(root->body[0])
                        : nullptr;
    const auto* m = a ? as<ast::MappedType>(a->type) : nullptr;
    CHECK(m && m->readonlyMod == "+readonly" && m->optionalMod == "-?");
  }
}
}  // namespace typescript_native_followup
