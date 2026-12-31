// The snobol language: its AST.
#pragma once

#include <cstdint>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace snobol::ast {

struct Expr : cursiv::Extends<cursiv::AstNode> {};

enum class Operator : std::uint8_t { add, subtract, multiply, divide, pow };

struct BinaryExpr : cursiv::Extends<Expr> {
  Expr* left;
  Operator op;
  Expr* right;
};

struct StringLiteral : cursiv::Extends<Expr> {
  string_view value;
};

struct IntegerLiteral : cursiv::Extends<Expr> {
  std::int64_t value;
};

// Expressions side by side are concatenated; none gives the null string.
struct Subscript : cursiv::Extends<cursiv::AstNode> {
  vector<Expr*> value;
};

// `&name` denotes a keyword. Native indirect references use `$` and are a
// separate expression family.
struct Subject : cursiv::Extends<Expr> {
  bool keyword = false;
  string_view name;
  // What the subscripts select from when it is not `name`: `A[1]` in `A[1][2]`.
  Expr* element = nullptr;
  vector<Subscript*> subscript;
};

enum class Builtin : std::uint8_t {
  ident,
  differ,
  eq,
  ne,
  ge,
  le,
  lt,
  integer,
  lgt,
  atan,
  chop,
  cos,
  exp,
  ln,
  remdr,
  sin,
  tan,
  date,
  dupl,
  reverse,
  replace,
  size,
  trim,
  array_,
  sort,
  table,
  break_,
};

struct FunctionCall : cursiv::Extends<Expr> {
  Builtin fn;
  vector<Expr*> args;
};

struct ListExpr : cursiv::Extends<Expr> {
  vector<Expr*> items;
};

struct Statement;

// A `:` with nothing in it is a legal, empty transfer: mode and label both
// stay empty, toEnd stays false.
struct Transfer : cursiv::Extends<cursiv::AstNode> {
  string_view mode;
  bool toEnd = false;
  reference<Statement> label;
  Transfer* next = nullptr;  // the other conditional branch, in source order
};

struct Line : cursiv::Extends<cursiv::AstNode> {};

// A line that only names its label has no subject.
struct Statement : cursiv::Extends<Line> {
  string_view name;      // the label, in the first column
  string_view indented;  // the first word of an indented statement
  Subject* subject = nullptr;
  Expr* pattern = nullptr;
  boolean hasReplacement = false;
  vector<Expr*> replacement;
  Transfer* transfer = nullptr;
};

struct GotoLine : cursiv::Extends<Line> {
  Transfer* transfer = nullptr;
};

struct CommentLine : cursiv::Extends<Line> {
  string_view text;
};

struct EndLine : cursiv::Extends<Line> {};

struct Program : cursiv::Extends<cursiv::AstNode> {
  vector<Line*> lines;
};

}  // namespace snobol::ast
