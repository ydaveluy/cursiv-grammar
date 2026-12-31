#pragma once

#include <string_view>
#include <variant>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace metamath::ast {

struct IncludeStmt : cursiv::Extends<cursiv::AstNode> {
  string_view filename;
};

// A math symbol that `$c` or `$v` declares, and a use of one.
struct Symbol : cursiv::Extends<cursiv::AstNode> {
  string_view name;
};
struct SymbolRef : cursiv::Extends<cursiv::AstNode> {
  reference<Symbol> symbol;
};

using MathItem = std::variant<Symbol*, SymbolRef*, IncludeStmt*>;

struct MathStatement : cursiv::Extends<cursiv::AstNode> {
  vector<MathItem> math;
};
struct ConstantStmt : cursiv::Extends<MathStatement> {};
struct VariableStmt : cursiv::Extends<MathStatement> {};
struct DisjointStmt : cursiv::Extends<MathStatement> {};

struct LabeledStatement : cursiv::Extends<MathStatement> {
  string_view name;
};
struct FloatingStmt : cursiv::Extends<LabeledStatement> {};
struct EssentialStmt : cursiv::Extends<LabeledStatement> {};
struct AxiomStmt : cursiv::Extends<LabeledStatement> {};

struct LabelRef;

// A step with a tag or a target: `target` is the hypothesis or the theorem that
// it proves, `name` the tag that later steps of the proof repeat. `label` is
// absent for `?`.
struct ProofStep : cursiv::Extends<cursiv::AstNode> {
  reference<LabeledStatement> target;
  string_view name;
  LabelRef* label;
};
// A label of a statement or of a step, named in a proof.
struct LabelRef : cursiv::Extends<cursiv::AstNode> {
  reference<LabeledStatement, ProofStep> target;
};
// The text is `?`.
using ProofItem =
    std::variant<std::string_view, LabelRef*, ProofStep*, IncludeStmt*>;
struct UncompressedProof : cursiv::Extends<cursiv::AstNode> {
  vector<ProofItem> steps;
};
using LabelItem = std::variant<LabelRef*, IncludeStmt*>;
using BlockItem = std::variant<std::string_view, IncludeStmt*>;
struct CompressedProof : cursiv::Extends<cursiv::AstNode> {
  vector<LabelItem> labels;
  vector<BlockItem> blocks;
};
using Proof = std::variant<UncompressedProof*, CompressedProof*>;
struct ProvableStmt : cursiv::Extends<LabeledStatement> {
  Proof proof;
};

struct DeferredStmt : cursiv::Extends<MathStatement> {
  Proof proof;
};
struct ScopeOpen : cursiv::Extends<cursiv::AstNode> {};
struct ScopeClose : cursiv::Extends<cursiv::AstNode> {};
using Stmt =
    std::variant<IncludeStmt*, DeferredStmt*, ScopeOpen*, ScopeClose*,
                 ConstantStmt*, VariableStmt*, DisjointStmt*, FloatingStmt*,
                 EssentialStmt*, AxiomStmt*, ProvableStmt*>;
struct Database : cursiv::Extends<cursiv::AstNode> {
  vector<Stmt> stmts;
};

}  // namespace metamath::ast
