#pragma once

#include <string>
#include <unordered_set>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/syntax-tree/Cst.hpp"
#include "matlab/ast.hpp"

namespace matlab_cells_cases {
namespace a = matlab::ast;
inline std::string expression(const a::Expr* node);

template <class Args>
inline std::string arguments(const Args& args) {
  std::string text;
  for (const auto* arg : args) {
    if (!text.empty()) text += ',';
    text += arg ? (arg->all ? ":" : expression(arg->value)) : "<null>";
  }
  return text;
}

template <class Rows>
inline std::string rows(const Rows& sourceRows) {
  std::string text;
  for (const auto* row : sourceRows) {
    if (!text.empty()) text += ';';
    text += '[';
    bool first = true;
    if (row)
      for (const auto* element : row->elements) {
        if (!first) text += ',';
        first = false;
        text += expression(element);
      }
    text += ']';
  }
  return text;
}

inline std::string expression(const a::Expr* node) {
  if (!node) return "<null>";
  if (const auto* n = cursiv::ast_cast<a::Ident>(node))
    return std::string(n->name);
  if (const auto* n = cursiv::ast_cast<a::NumberLit>(node)) {
    for (unsigned i = 0; i <= 4; ++i)
      if (n->value == i) return std::to_string(i);
    return std::to_string(n->value);
  }
  if (const auto* n = cursiv::ast_cast<a::StringLit>(node))
    return "str(" + std::string(n->value) + ")";
  if (const auto* n = cursiv::ast_cast<a::FunctionHandle>(node))
    return "handle(" + std::string(n->name) + ")";
  if (const auto* n = cursiv::ast_cast<a::CellLit>(node))
    return "cell(" + rows(n->rows) + ")";
  if (const auto* n = cursiv::ast_cast<a::ArrayLit>(node))
    return "array(" + rows(n->rows) + ")";
  if (const auto* n = cursiv::ast_cast<a::IndexExpr>(node))
    return "named(" + std::string(n->name) + ";" + arguments(n->args) + ")";
  if (const auto* n = cursiv::ast_cast<a::SubscriptExpr>(node))
    return std::string(n->braces ? "brace(" : "round(") +
           expression(n->object) + ";" + arguments(n->args) + ")";
  if (const auto* n = cursiv::ast_cast<a::MemberExpr>(node))
    return "member(" + expression(n->object) + ";" + std::string(n->name) + ")";
  if (const auto* n = cursiv::ast_cast<a::BinaryExpr>(node)) {
    const char* op = "?";
    switch (n->op) {
      case a::Operator::range:
        op = ":";
        break;
      case a::Operator::add:
        op = "+";
        break;
      case a::Operator::subtract:
        op = "-";
        break;
      case a::Operator::multiply:
        op = "*";
        break;
      default:
        break;
    }
    return "(" + std::string(op) + " " + expression(n->left) + " " +
           expression(n->right) + ")";
  }
  if (const auto* n = cursiv::ast_cast<a::PostfixOpExpr>(node))
    return "post(" + expression(n->operand) + std::string(n->op) + ")";
  if (const auto* n = cursiv::ast_cast<a::ParenExpr>(node))
    return "group(" + expression(n->inner) + ")";
  return "<unexpected-expression>";
}

inline void run(const cursiv::Parser& parser,
                const cursiv::AstReflection& reflection) {
  struct Case {
    const char* name;
    const char* source;
    bool accepted;
    const char* target;
    const char* value;
  };
  const Case cases[] = {
      {"empty-literal", "C = {};\n", true, "C", "cell()"},
      {"one-cell-literal", "C = {1};\n", true, "C", "cell([1])"},
      {"heterogeneous-row", "C = {1,'text',@sin};\n", true, "C",
       "cell([1,str(text),handle(sin)])"},
      {"two-rows", "C = {1,2;3,4};\n", true, "C", "cell([1,2];[3,4])"},
      {"nested-cell-and-array", "C = {{1;2},[3,4]};\n", true, "C",
       "cell([cell([1];[2]),array([3,4])])"},
      {"read-one-content", "x = C{1};\n", true, "x", "brace(C;1)"},
      {"read-multidim-content", "x = C{2,3};\n", true, "x", "brace(C;2,3)"},
      {"write-content", "C{1,3} = 'text';\n", true, "brace(C;1,3)",
       "str(text)"},
      {"replace-cell-subset", "C(1,1:2) = {'a','b'};\n", true,
       "named(C;1,(: 1 2))", "cell([str(a),str(b)])"},
      {"concatenate-content-range", "x = [C{2,1:2}];\n", true, "x",
       "array([brace(C;2,(: 1 2))])"},
      {"nested-curly-access", "x = C{1}{2};\n", true, "x",
       "brace(brace(C;1);2)"},
      {"array-inside-cell", "x = C{2,3}(2,:);\n", true, "x",
       "round(brace(C;2,3);2,:)"},
      {"member-inside-cell", "x = C{2}.f2;\n", true, "x",
       "member(brace(C;2);f2)"},
      {"function-inside-cell", "y = C{2}(pi);\n", true, "y",
       "round(brace(C;2);pi)"},
      {"spaced-braces", "x = [C {2}];\n", true, "x", "array([C,cell([2])])"},
      {"transposed-fields", "x = [s.a', s.b'];\n", true, "x",
       "array([post(member(s;a)'),post(member(s;b)')])"},
      {"transpose-then-string", "x = {a' C{1}' 'c'};\n", true, "x",
       "cell([post(a'),post(brace(C;1)'),str(c)])"},
      {"string-after-field", "x = [s.a 'c'];\n", true, "x",
       "array([member(s;a),str(c)])"},
      {"quote-after-gap", "x = [a '];\n", false, "", ""},
      {"literal-missing-close", "C = {1,2;\n", false, "", ""},
      {"literal-wrong-close", "C = {1,2];\n", false, "", ""},
      {"nested-literal-missing-close", "C = {{1};\n", false, "", ""},
      {"contents-missing-close", "x = C{1;\n", false, "", ""},
      {"contents-wrong-close", "x = C{1);\n", false, "", ""},
      {"nested-contents-wrong-close", "x = C{1}{2);\n", false, "", ""},
      {"round-suffix-wrong-close", "x = C{1}(2};\n", false, "", ""},
      {"member-name-missing", "x = C{1}.;\n", false, "", ""},
  };

  for (const auto& test : cases) {
    if (!test.accepted) {
      const auto rejected = parser.parse(test.source, cursiv::kNoCancel);
      CHECK(!rejected.accepted || rejected.cst().recovered() ||
            !rejected.diagnostics.empty() || !rejected.valueAs<a::File>());
      continue;
    }
    const auto result =
        cursiv::test::expectCleanParse(parser, test.source, test.name);
    const auto* file = result.valueAs<a::File>();
    CHECK(file != nullptr);
    if (!file) continue;
    CHECK(result.cst().text() == test.source);
    const auto* assignment =
        !file->statements.empty()
            ? cursiv::ast_cast<a::AssignStmt>(file->statements[0])
            : nullptr;
    CHECK(assignment && assignment->target && assignment->value);
    if (assignment && assignment->target && assignment->value) {
      const auto target = expression(assignment->target);
      const auto value = expression(assignment->value);

      CHECK(target == test.target);
      CHECK(value == test.value);
    }
    for (std::size_t i = 1; i < file->statements.size(); ++i) {
      const auto* empty = cursiv::ast_cast<a::ExprStmt>(file->statements[i]);
      CHECK(empty && !empty->value);
    }
    std::unordered_set<const cursiv::AstNode*> seen;
    std::vector<const cursiv::AstNode*> pending = {result.value};
    while (!pending.empty()) {
      const auto* node = pending.back();
      pending.pop_back();
      if (!seen.insert(node).second) {
        CHECK(!"unique typed ownership");
        continue;
      }
      CHECK(node->cstNodeId < result.cst().size());
      if (node->cstNodeId < result.cst().size()) {
        const auto text = result.cst().text(node->cstNodeId);
        if (cursiv::ast_cast<a::CellLit>(node))
          CHECK(text.starts_with("{") && text.ends_with("}"));
        if (const auto* subscript = cursiv::ast_cast<a::SubscriptExpr>(node)) {
          CHECK(subscript->object &&
                subscript->object->cstNodeId < result.cst().size() &&
                result.cst()[node->cstNodeId].begin ==
                    result.cst()[subscript->object->cstNodeId].begin &&
                text.ends_with(subscript->braces ? "}" : ")"));
        }
        if (const auto* member = cursiv::ast_cast<a::MemberExpr>(node)) {
          CHECK(member->object &&
                member->object->cstNodeId < result.cst().size() &&
                result.cst()[node->cstNodeId].begin ==
                    result.cst()[member->object->cstNodeId].begin &&
                text.ends_with("." + std::string(member->name)));
        }
      }
      reflection.visitProperties(*node, [&](auto, auto, const auto& child) {
        CHECK(child.parent == node && node->cstNodeId < result.cst().size() &&
              child.cstNodeId < result.cst().size() &&
              result.cst().contains(node->cstNodeId, child.cstNodeId));
        pending.push_back(&child);
      });
    }
    CHECK(seen.size() == result.nodes().size() && !result.value->parent);
  }
}
}  // namespace matlab_cells_cases
