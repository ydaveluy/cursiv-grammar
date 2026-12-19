#pragma once

#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "ltl/CoreServices.hpp"
#include "ltl/ast.hpp"

inline void ltl_regressions(ltl::LtlCoreServices& services) {
  namespace ast = ltl::ast;
  const std::string source = "a1 || b_2 && c3 -> d_4 <-> e5";
  const auto result = services.parser->parse(source, cursiv::kNoCancel);
  CHECK(result.accepted && !result.cst().recovered() &&
        result.diagnostics.empty());
  const auto* equivalence = cursiv::ast_cast<ast::BinaryExpr>(result.value);
  const auto* implication =
      equivalence ? cursiv::ast_cast<ast::BinaryExpr>(equivalence->left)
                  : nullptr;
  const auto* disjunction =
      implication ? cursiv::ast_cast<ast::BinaryExpr>(implication->left)
                  : nullptr;
  const auto* conjunction =
      disjunction ? cursiv::ast_cast<ast::BinaryExpr>(disjunction->right)
                  : nullptr;
  CHECK(equivalence && equivalence->op == ast::BinaryOp::equivalent &&
        !equivalence->parent);
  CHECK(implication && implication->op == ast::BinaryOp::implies &&
        implication->parent == equivalence);
  CHECK(conjunction && conjunction->op == ast::BinaryOp::land &&
        conjunction->parent == disjunction);
  CHECK(disjunction && disjunction->op == ast::BinaryOp::lor &&
        disjunction->parent == implication);
  if (disjunction) {
    const auto* a = cursiv::ast_cast<ast::AtomicProp>(disjunction->left);
    const auto* b = conjunction
                        ? cursiv::ast_cast<ast::AtomicProp>(conjunction->left)
                        : nullptr;
    CHECK(a && a->name == "a1" && a->parent == disjunction && b &&
          b->name == "b_2" && b->parent == conjunction);
  }
  if (equivalence && implication && conjunction) {
    const auto* c = cursiv::ast_cast<ast::AtomicProp>(conjunction->right);
    const auto* d = cursiv::ast_cast<ast::AtomicProp>(implication->right);
    const auto* e = cursiv::ast_cast<ast::AtomicProp>(equivalence->right);
    CHECK(c && c->name == "c3" && c->parent == conjunction && d &&
          d->name == "d_4" && d->parent == implication && e &&
          e->name == "e5" && e->parent == equivalence);
    const auto span = result.cst()[equivalence->cstNodeId];
    CHECK(span.begin == 0 && span.end == source.size());
  }
  CHECK(result.nodes().size() == 9);
  {
    const auto parsed =
        services.parser->parse("a -> b -> c", cursiv::kNoCancel);
    const auto* top = cursiv::ast_cast<ast::BinaryExpr>(parsed.value);
    const auto* rhs =
        top ? cursiv::ast_cast<ast::BinaryExpr>(top->right) : nullptr;
    CHECK(parsed.accepted && !parsed.cst().recovered() &&
          parsed.diagnostics.empty());
    CHECK(top && top->op == ast::BinaryOp::implies && rhs &&
          rhs->op == ast::BinaryOp::implies && rhs->parent == top);
  }
  {
    const auto parsed = services.parser->parse("a M b && c", cursiv::kNoCancel);
    const auto* top = cursiv::ast_cast<ast::BinaryExpr>(parsed.value);
    const auto* lhs =
        top ? cursiv::ast_cast<ast::BinaryExpr>(top->left) : nullptr;
    CHECK(parsed.accepted && !parsed.cst().recovered() &&
          parsed.diagnostics.empty());
    CHECK(top && top->op == ast::BinaryOp::land && lhs &&
          lhs->op == ast::BinaryOp::strong_release && lhs->parent == top);
  }

  {
    const auto parsed = services.parser->parse("aUb", cursiv::kNoCancel);
    const auto* atom = cursiv::ast_cast<ast::AtomicProp>(parsed.value);
    CHECK(parsed.accepted && !parsed.cst().recovered() &&
          parsed.diagnostics.empty());
    CHECK(atom && atom->name == "aUb" && parsed.nodes().size() == 1);
  }
  {
    const auto parsed =
        services.parser->parse("X(¬p U <>q)", cursiv::kNoCancel);
    const auto* next = cursiv::ast_cast<ast::UnaryExpr>(parsed.value);
    const auto* until =
        next ? cursiv::ast_cast<ast::BinaryExpr>(next->operand) : nullptr;
    const auto* notP =
        until ? cursiv::ast_cast<ast::UnaryExpr>(until->left) : nullptr;
    const auto* eventually =
        until ? cursiv::ast_cast<ast::UnaryExpr>(until->right) : nullptr;
    CHECK(parsed.accepted && !parsed.cst().recovered() &&
          parsed.diagnostics.empty());
    CHECK(next && next->op == ast::UnaryOp::next && until &&
          until->op == ast::BinaryOp::until && until->parent == next);
    CHECK(notP && notP->op == ast::UnaryOp::negate && notP->parent == until &&
          eventually && eventually->op == ast::UnaryOp::finally &&
          eventually->parent == until);
  }
  {
    const auto parsed =
        services.parser->parse("a && a || true", cursiv::kNoCancel);
    const auto* top = cursiv::ast_cast<ast::BinaryExpr>(parsed.value);
    const auto* both =
        top ? cursiv::ast_cast<ast::BinaryExpr>(top->left) : nullptr;
    CHECK(parsed.accepted && !parsed.cst().recovered() &&
          parsed.diagnostics.empty());
    CHECK(top && top->op == ast::BinaryOp::lor && both &&
          both->op == ast::BinaryOp::land && both->left != both->right &&
          parsed.nodes().size() == 5);
  }
}
