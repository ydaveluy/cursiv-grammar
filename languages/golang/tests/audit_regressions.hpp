#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "golang/ast.hpp"

namespace audit_regressions {

template <class T>
const T* as(const cursiv::AstNode* node) {
  return node && node->type == &cursiv::kAstTypeTag<T>
             ? static_cast<const T*>(node)
             : nullptr;
}

inline void run(const cursiv::Parser& parser) {
  using namespace golang;

  const auto body = [](const cursiv::ParseResult& result) {
    const auto* file = as<ast::SourceFile>(result.value);
    const auto* fn = file && file->decls.size() == 1
                         ? as<ast::FuncDecl>(file->decls[0])
                         : nullptr;
    return fn ? fn->body : nullptr;
  };
  const auto call_named = [](const ast::Expr* expr, const char* name) {
    const auto* call = as<ast::CallExpr>(expr);
    const auto* id = call ? as<ast::Ident>(call->callee) : nullptr;
    return call && call->args.empty() && id && id->name == name &&
           id->parent == call;
  };

  // scanner.Scanner inserts ';' after ')', including an LF in a comment.
  // A lone CR is whitespace, and a same-line suffix remains an actual call.
  struct Gap {
    const char* text;
    bool separates;
  };
  for (const Gap gap :
       {Gap{"\n", true}, Gap{"\r\n", true}, Gap{"/*a\nb*/", true},
        Gap{"//a\n", true}, Gap{" ", false}, Gap{"\r", false},
        Gap{"/*a*/", false}}) {
    const std::string text =
        std::string("package p\nfunc f(){ h()") + gap.text + "(g()) }\n";
    const auto r = cursiv::test::expectCleanParse(parser, text, text);
    const auto* b = body(r);
    CHECK(b && b->stmts.size() == (gap.separates ? 2u : 1u));
    if (!b || b->stmts.size() != (gap.separates ? 2u : 1u)) continue;
    const auto* first = as<ast::ExprStmt>(b->stmts[0]);
    if (gap.separates) {
      const auto* second = as<ast::ExprStmt>(b->stmts[1]);
      const auto* paren = second ? as<ast::ParenExpr>(second->value) : nullptr;
      CHECK(first && call_named(first->value, "h") && paren &&
            call_named(paren->inner, "g") && first->parent == b &&
            second->parent == b && paren->parent == second &&
            paren->inner->parent == paren);
    } else {
      const auto* outer = first ? as<ast::CallExpr>(first->value) : nullptr;
      CHECK(outer && call_named(outer->callee, "h") &&
            outer->args.size() == 1 && call_named(outer->args[0], "g") &&
            outer->callee->parent == outer && outer->args[0]->parent == outer);
    }
  }

  {
    const auto r = cursiv::test::expectCleanParse(
        parser, "package p\nfunc f(){ f(fmt.Println) }\n");
    const auto* b = body(r);
    const auto* statement =
        b && b->stmts.size() == 1 ? as<ast::ExprStmt>(b->stmts[0]) : nullptr;
    const auto* call =
        statement ? as<ast::CallExpr>(statement->value) : nullptr;
    const auto* selector = call && call->args.size() == 1
                               ? as<ast::SelectorExpr>(call->args[0])
                               : nullptr;
    CHECK(selector && selector->field == "Println");
  }

  for (const char* op : {"+", "-", "*", "&", "^", "<-"}) {
    const std::string text =
        std::string("package p\nfunc f(){ h()\n") + op + "g() }\n";
    const auto r = cursiv::test::expectCleanParse(parser, text, text);
    const auto* b = body(r);
    const auto* first =
        b && b->stmts.size() == 2 ? as<ast::ExprStmt>(b->stmts[0]) : nullptr;
    const auto* second =
        b && b->stmts.size() == 2 ? as<ast::ExprStmt>(b->stmts[1]) : nullptr;
    const auto* unary = second ? as<ast::UnaryExpr>(second->value) : nullptr;
    CHECK(first && call_named(first->value, "h") && unary && unary->op == op &&
          call_named(unary->operand, "g") && unary->parent == second &&
          unary->operand->parent == unary);
  }

  {
    const auto r = cursiv::test::expectCleanParse(
        parser,
        "package p\nfunc f(){ x := a +\nb*c-d; y := pkg.\nF(); ch <- x }\n");
    const auto* b = body(r);
    const auto* x = b && b->stmts.size() == 3
                        ? as<ast::ShortVarDecl>(b->stmts[0])
                        : nullptr;
    const auto* minus = x && x->values.size() == 1
                            ? as<ast::BinaryExpr>(x->values[0])
                            : nullptr;
    const auto* plus = minus ? as<ast::BinaryExpr>(minus->left) : nullptr;
    const auto* times = plus ? as<ast::BinaryExpr>(plus->right) : nullptr;
    const auto* y = b && b->stmts.size() == 3
                        ? as<ast::ShortVarDecl>(b->stmts[1])
                        : nullptr;
    const auto* call =
        y && y->values.size() == 1 ? as<ast::CallExpr>(y->values[0]) : nullptr;
    const auto* selector = call ? as<ast::SelectorExpr>(call->callee) : nullptr;
    CHECK(minus && minus->op == "-" && plus && plus->op == "+" && times &&
          times->op == "*" && times->parent == plus && plus->parent == minus &&
          selector && selector->field == "F" && as<ast::SendStmt>(b->stmts[2]));
  }

  {
    const auto r = cursiv::test::expectCleanParse(
        parser,
        "package p\nfunc f(){ if x := g()\nx > 0 {}\n"
        "for i := 0\ni < 10\ni++ {}\nswitch x := g()\nx { case 1: } }\n");
    const auto* b = body(r);
    const auto* branch =
        b && b->stmts.size() == 3 ? as<ast::IfStmt>(b->stmts[0]) : nullptr;
    const auto* loop =
        b && b->stmts.size() == 3 ? as<ast::ForStmt>(b->stmts[1]) : nullptr;
    const auto* sw = b && b->stmts.size() == 3
                         ? as<ast::ExprSwitchStmt>(b->stmts[2])
                         : nullptr;
    const auto* cond = branch ? as<ast::BinaryExpr>(branch->cond) : nullptr;
    const auto* post = loop ? as<ast::IncDecStmt>(loop->post) : nullptr;
    const auto* tag = sw ? as<ast::Ident>(sw->tag) : nullptr;
    CHECK(branch && as<ast::ShortVarDecl>(branch->init) && cond &&
          cond->op == ">" && branch->init->parent == branch &&
          branch->cond->parent == branch && loop &&
          as<ast::ShortVarDecl>(loop->init) &&
          as<ast::BinaryExpr>(loop->cond) && post && post->op == "++" &&
          loop->init->parent == loop && loop->cond->parent == loop &&
          post->parent == loop && sw && as<ast::ShortVarDecl>(sw->init) &&
          tag && tag->name == "x" && sw->cases.size() == 1);
  }

  for (const char* spelling : {"089i", "0123i", "0_8_9i", "0x_FFi", "0b101i"}) {
    const std::string text =
        std::string("package p\nvar x = ") + spelling + "\n";
    const auto r = cursiv::test::expectCleanParse(parser, text, text);
    const auto* f = as<ast::SourceFile>(r.value);
    const auto* d =
        f && f->decls.size() == 1 ? as<ast::VarDecl>(f->decls[0]) : nullptr;
    const auto* spec = d && d->specs.size() == 1 ? d->specs[0] : nullptr;
    const auto* lit = spec && spec->values.size() == 1
                          ? as<ast::ImaginaryLit>(spec->values[0])
                          : nullptr;
    CHECK(lit && lit->text == spelling && lit->parent == spec);
  }

  {
    const auto r = cursiv::test::expectCleanParse(
        parser,
        "package p\nfunc f(){ g[[]int, map[string]int,](nil); g[int,](nil); "
        "g([]int) }\n");
    const auto* b = body(r);
    const auto* stmt =
        b && b->stmts.size() == 3 ? as<ast::ExprStmt>(b->stmts[0]) : nullptr;
    const auto* call = stmt ? as<ast::CallExpr>(stmt->value) : nullptr;
    const auto* index = call ? as<ast::IndexExpr>(call->callee) : nullptr;
    const auto* first = index && index->indices.size() == 2
                            ? as<ast::TypeExpr>(index->indices[0])
                            : nullptr;
    const auto* second = index && index->indices.size() == 2
                             ? as<ast::TypeExpr>(index->indices[1])
                             : nullptr;
    const auto* slice = first ? as<ast::SliceType>(first->type) : nullptr;
    const auto* map = second ? as<ast::MapType>(second->type) : nullptr;
    CHECK(index && slice && map && first->parent == index &&
          second->parent == index && slice->parent == first &&
          map->parent == second && as<ast::NamedType>(slice->elem) &&
          as<ast::NamedType>(map->key) && as<ast::NamedType>(map->elem));
    const auto* plainStmt =
        b && b->stmts.size() == 3 ? as<ast::ExprStmt>(b->stmts[1]) : nullptr;
    const auto* plainCall =
        plainStmt ? as<ast::CallExpr>(plainStmt->value) : nullptr;
    const auto* plainIndex =
        plainCall ? as<ast::IndexExpr>(plainCall->callee) : nullptr;
    CHECK(plainIndex && plainIndex->indices.size() == 1 &&
          as<ast::Ident>(plainIndex->indices[0]));
    const auto* typeStmt =
        b && b->stmts.size() == 3 ? as<ast::ExprStmt>(b->stmts[2]) : nullptr;
    const auto* typeCall =
        typeStmt ? as<ast::CallExpr>(typeStmt->value) : nullptr;
    const auto* typeArg = typeCall && typeCall->args.size() == 1
                              ? as<ast::TypeExpr>(typeCall->args[0])
                              : nullptr;
    CHECK(typeArg && as<ast::SliceType>(typeArg->type) &&
          typeArg->parent == typeCall);
  }

  {
    const auto r = cursiv::test::expectCleanParse(
        parser, "package p\nfunc f(){ ;;h();;label:;g() }\n");
    const auto* b = body(r);
    const auto* label =
        b && b->stmts.size() == 6 ? as<ast::LabeledStmt>(b->stmts[4]) : nullptr;
    CHECK(b && b->stmts.size() == 6 && as<ast::EmptyStmt>(b->stmts[0]) &&
          as<ast::EmptyStmt>(b->stmts[1]) && as<ast::ExprStmt>(b->stmts[2]) &&
          as<ast::EmptyStmt>(b->stmts[3]) && label && label->label == "label" &&
          as<ast::EmptyStmt>(label->stmt) && label->stmt->parent == label &&
          as<ast::ExprStmt>(b->stmts[5]));

    const auto c = cursiv::test::expectCleanParse(
        parser, "package p\nfunc f(){ switch { default: ;; } }\n");
    {
      const auto* b = body(c);
      const auto* sw = b && b->stmts.size() == 1
                           ? as<ast::ExprSwitchStmt>(b->stmts[0])
                           : nullptr;
      CHECK(sw && sw->cases.size() == 1 && sw->cases[0]->body.size() == 2 &&
            as<ast::EmptyStmt>(sw->cases[0]->body[0]) &&
            as<ast::EmptyStmt>(sw->cases[0]->body[1]));
    }
  }

  {
    const auto r = cursiv::test::expectCleanParse(
        parser, "package p\nfunc f(){ h() // comment\r(g())\n}\n");
    const auto* b = body(r);
    const auto* stmt =
        b && b->stmts.size() == 1 ? as<ast::ExprStmt>(b->stmts[0]) : nullptr;
    CHECK(stmt && call_named(stmt->value, "h"));

    for (const char* spelling : {"\"a\rb\"", "'\r'"}) {
      const std::string text =
          std::string("package p\nvar x = ") + spelling + "\n";
      const auto value = cursiv::test::expectCleanParse(parser, text, text);
      const auto* f = as<ast::SourceFile>(value.value);
      const auto* d =
          f && f->decls.size() == 1 ? as<ast::VarDecl>(f->decls[0]) : nullptr;
      const auto* spec = d && d->specs.size() == 1 ? d->specs[0] : nullptr;
      const auto* expr =
          spec && spec->values.size() == 1 ? spec->values[0] : nullptr;
      const auto* str = as<ast::StringLit>(expr);
      const auto* rune = as<ast::RuneLit>(expr);
      CHECK((str && str->text == spelling) || (rune && rune->text == spelling));
    }
  }
}

}  // namespace audit_regressions
