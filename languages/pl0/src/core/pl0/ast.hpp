// The pl0 language: its AST.
#pragma once

#include <cstdint>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace pl0::ast {

struct ConstDecl : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  string_view value;  // exact decimal lexeme; no parser-imposed integer bound
};

struct VarDecl : cursiv::Extends<cursiv::AstNode> {
  string_view name;
};

struct Procedure;

struct Expr : cursiv::Extends<cursiv::AstNode> {};

struct NameExpr : cursiv::Extends<Expr> {
  reference<ConstDecl, VarDecl> symbol;
};

struct NumberExpr : cursiv::Extends<Expr> {
  string_view value;  // exact decimal lexeme; no parser-imposed integer bound
};

struct GroupedExpr : cursiv::Extends<Expr> {
  Expr* expression;
};

enum class Operator : std::uint8_t { add, subtract, multiply, divide };

// The leading sign of an expression: attaches to its first term only, never
// to an operand after `*`, `/`, `+` or `-`.
struct UnaryExpr : cursiv::Extends<Expr> {
  Operator op;
  Expr* operand;
};

struct BinaryExpr : cursiv::Extends<Expr> {
  Expr* left;
  Operator op;
  Expr* right;
};

enum class RelOp : std::uint8_t { eq, ne, lt, le, gt, ge };

struct Cond : cursiv::Extends<cursiv::AstNode> {};

struct OddCond : cursiv::Extends<Cond> {
  Expr* operand;
};

struct CompareCond : cursiv::Extends<Cond> {
  Expr* left;
  RelOp op;
  Expr* right;
};

struct Stmt : cursiv::Extends<cursiv::AstNode> {};

struct AssignStmt : cursiv::Extends<Stmt> {
  reference<VarDecl> variable;
  Expr* value;
};

struct CallStmt : cursiv::Extends<Stmt> {
  reference<Procedure> procedure;
};

struct WriteStmt : cursiv::Extends<Stmt> {
  reference<ConstDecl, VarDecl> symbol;
};

struct ReadStmt : cursiv::Extends<Stmt> {
  reference<VarDecl> variable;
};

// `statement` may derive nothing (a dangling `;`, an empty procedure body):
// a concrete node marks that choice instead of a null slot.
struct EmptyStmt : cursiv::Extends<Stmt> {};

struct PrintStmt : cursiv::Extends<Stmt> {
  Expr* value;
};

struct CompoundStmt : cursiv::Extends<Stmt> {
  vector<Stmt*> statements;
};

struct IfStmt : cursiv::Extends<Stmt> {
  Cond* condition;
  Stmt* then;
};

struct WhileStmt : cursiv::Extends<Stmt> {
  Cond* condition;
  Stmt* body;
};

struct Block;

struct Procedure : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  Block* body;
};

struct Block : cursiv::Extends<cursiv::AstNode> {
  vector<ConstDecl*> consts;
  vector<VarDecl*> vars;
  vector<Procedure*> procedures;
  Stmt* body;
};

struct Program : cursiv::Extends<cursiv::AstNode> {
  Block* block;
};

}  // namespace pl0::ast
