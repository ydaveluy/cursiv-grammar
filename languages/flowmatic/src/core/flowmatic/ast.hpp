// The flowmatic language: its AST. Plain structs -- the grammar names
// their members, and the generated builder fills them.
#pragma once

#include <cstdint>
#include <variant>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace flowmatic::ast {

struct Statement : cursiv::Extends<cursiv::AstNode> {};

struct Line;

// An INPUT/OUTPUT file and its letter: `INVENTORY FILE-A` declares `A`.
struct FileBinding : cursiv::Extends<cursiv::AstNode> {
  string_view filename;
  string_view name;  // the letter, without `FILE-`
};

struct HspStmt : cursiv::Extends<Statement> {
  reference<FileBinding> file;
};

struct OutputStmt : cursiv::Extends<Statement> {
  vector<FileBinding*> files;
};

struct InputStmt : cursiv::Extends<Statement> {
  vector<FileBinding*> files;
};

struct JumpToStmt : cursiv::Extends<Statement> {
  reference<Line> target;
};

struct ReadItemStmt : cursiv::Extends<Statement> {
  reference<FileBinding> file;
};

struct WriteItemStmt : cursiv::Extends<Statement> {
  reference<FileBinding> file;
  bool punched = false;
};

struct TransferStmt : cursiv::Extends<Statement> {
  reference<FileBinding> from;
  reference<FileBinding> to;
};

enum class Cond : std::uint8_t { equal, greater, less, end_of_data };

struct IfStmt : cursiv::Extends<Statement> {
  Cond cond;
  reference<Line> target;
};

struct OtherwiseStmt : cursiv::Extends<Statement> {
  reference<Line> target;
};

struct RewindStmt : cursiv::Extends<Statement> {
  reference<FileBinding> file;
};

struct StopStmt : cursiv::Extends<Statement> {};

struct CompareStmt : cursiv::Extends<Statement> {
  string_view leftField;
  reference<FileBinding> leftFile;
  string_view rightField;
  reference<FileBinding> rightFile;
};

struct Value : cursiv::Extends<cursiv::AstNode> {
  string_view text;
  reference<FileBinding> file;
  bool quoted = false;
};

struct MoveStmt : cursiv::Extends<Statement> {
  Value* source = nullptr;
  Value* destination = nullptr;
};

enum class ArithmeticOp : std::uint8_t { add, subtract, multiply, divide };

struct ArithmeticStmt : cursiv::Extends<Statement> {
  ArithmeticOp op;
  Value* left = nullptr;
  Value* right = nullptr;
  Value* result = nullptr;
};

struct PrintItemStmt : cursiv::Extends<Statement> {
  reference<FileBinding> file;
};

struct ExecuteStmt : cursiv::Extends<Statement> {
  reference<Line> first;
  reference<Line> last;
};

// SET patches the target of a prior operation: `which` names the operation
// being rewritten, `target` its new destination.
struct SetStmt : cursiv::Extends<Statement> {
  reference<Line> which;
  reference<Line> target;
};

struct TestStmt : cursiv::Extends<Statement> {
  string_view field;
  reference<FileBinding> file;
  Value* against = nullptr;
};

struct CloseOutStmt : cursiv::Extends<Statement> {
  vector<reference<FileBinding>> files;
};

struct Line : cursiv::Extends<cursiv::AstNode> {
  string_view name;  // the operation number, without leading zeros
  vector<Statement*> statements;
};

struct Program : cursiv::Extends<cursiv::AstNode> {
  boolean hasEnd;
  vector<Line*> lines;
};

}  // namespace flowmatic::ast
