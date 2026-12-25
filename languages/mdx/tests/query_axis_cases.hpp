#pragma once

#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "mdx/ast.hpp"

namespace mdx_query_axes {
inline void run(const auto& services) {
  struct Case {
    const char* id;
    const char* source;
    bool valid;
  };
  const Case cases[] = {
      {"having", "SELECT {} HAVING [Measures].[Value]>0 ON 0 FROM Sales", true},
      {"properties-having",
       "SELECT NON EMPTY {} DIMENSION PROPERTIES [Name] HAVING "
       "[Measures].[Value]>0 ON AXIS(1-1) FROM Sales",
       true},
      {"axis-expression", "SELECT {} ON AXIS(1-1) FROM Sales", true},
      {"bare-expression", "SELECT {} ON 1-1 FROM Sales", true},
      {"parenthesized-expression", "SELECT {} ON AXIS((0)) FROM Sales", true},
      {"unknown-lower-axis",
       "SELECT {} ON AXIS([AxisNumber]), {} ON ROWS FROM Sales", true},
      {"lowercase-keyword", "select {} having 1>0 on axis(0) from Sales", true},
      {"literal-api", "SELECT {} ON AXIS(0) FROM Sales", true},
      {"alias-api", "SELECT {} ON COLUMNS FROM Sales", true},
      {"ordinal-comment", "SELECT {} ON 0 /* position */ FROM Sales", true},
      {"bare-name-expression", "SELECT {} ON [AxisNumber] FROM Sales", true},
      {"missing-having-expression", "SELECT {} HAVING ON 0 FROM Sales", false},
      {"double-having", "SELECT {} HAVING 1 HAVING 2 ON 0 FROM Sales", false},
      {"having-after-on", "SELECT {} ON 0 HAVING 1 FROM Sales", false},
      {"missing-axis-expression", "SELECT {} ON AXIS() FROM Sales", false},
      {"unfinished-axis-expression", "SELECT {} ON AXIS(1-) FROM Sales", false},
      {"unfinished-bare-expression", "SELECT {} ON 1- FROM Sales", false},
      {"axis-comma-expression", "SELECT {} ON AXIS(0,1) FROM Sales", false},
      {"trailing-axis-comma", "SELECT {} ON 0, FROM Sales", false},
      {"duplicate-known", "SELECT {} ON COLUMNS, {} ON AXIS(0) FROM Sales",
       false},
      {"gap-known", "SELECT {} ON ROWS FROM Sales", false},
      {"range-known", "SELECT {} ON AXIS(128) FROM Sales", false},
      {"invalid-alias", "SELECT {} ON UNKNOWN FROM Sales", false},
      {"word-alias", "SELECT {} ON DIMENSION FROM Sales", false},
      {"names-and-expressions",
       "SELECT {} ON 0 /* first */, {} ON Pages.Next, {} ON AXIS(2), "
       "{} ON AXIS(Last) FROM Sales",
       true},
  };
  for (const auto& test : cases) {
    const auto v = cursiv::test::validationHelper(services, test.source);
    const auto& r = v.document->parseResult;
    const bool clean =
        r.accepted && !r.cst().recovered() && v.diagnostics.empty();
    CHECK(clean == test.valid);
    if (!clean) continue;
    const auto* root = r.template valueAs<mdx::ast::SelectStatement>();
    REQUIRE(root);
    CHECK(root->parent == v.document.get());
    REQUIRE(!root->axes.empty());
    bool owned = true;
    std::unordered_set<const cursiv::AstNode*> seen;

    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      if (!seen.insert(&node).second) {
        owned = false;

        return;
      }
      services.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            const bool parent = child.parent == &node;
            const bool contained =
                node.cstNodeId < r.cst().size() &&
                child.cstNodeId < r.cst().size() &&
                r.cst().contains(node.cstNodeId, child.cstNodeId);

            owned &= parent && contained;
            self(self, child);
          });
    };
    walk(walk, *root);
    REQUIRE(owned);
    REQUIRE(seen.size() == r.nodes().size());
    const auto* axis = root->axes[0];
    if (std::string_view(test.id) == "properties-having") {
      const auto* ordinal =
          cursiv::ast_cast<mdx::ast::BinaryExpr>(axis->axisExpression);
      const auto* having = cursiv::ast_cast<mdx::ast::BinaryExpr>(axis->having);
      const auto* left =
          ordinal ? cursiv::ast_cast<mdx::ast::NumberLiteral>(ordinal->left)
                  : nullptr;
      const auto* right =
          ordinal ? cursiv::ast_cast<mdx::ast::NumberLiteral>(ordinal->right)
                  : nullptr;
      REQUIRE(axis->nonEmpty);
      REQUIRE(axis->axisFunction);
      CHECK(axis->axisName.empty());
      REQUIRE(axis->dimProps.size() == 1);
      REQUIRE(axis->dimProps[0]->parts.size() == 1);
      CHECK(axis->dimProps[0]->parts[0] == "Name");
      REQUIRE(ordinal);
      CHECK(ordinal->op == mdx::ast::BinaryOp::subtract);
      REQUIRE(left);
      CHECK(left->value == 1);
      REQUIRE(right);
      CHECK(right->value == 1);
      REQUIRE(having);
      CHECK(having->op == mdx::ast::BinaryOp::gt);
    }
    if (std::string_view(test.id) == "names-and-expressions") {
      REQUIRE(root->axes.size() == 4);
      CHECK(root->axes[0]->axisName == "0" && !root->axes[0]->axisExpression);
      CHECK(root->axes[1]->axisName.empty() &&
            cursiv::ast_cast<mdx::ast::MemberAccess>(
                root->axes[1]->axisExpression));
      CHECK(root->axes[2]->axisName == "2" && !root->axes[2]->axisExpression);
      CHECK(root->axes[3]->axisName.empty() &&
            cursiv::ast_cast<mdx::ast::Identifier>(
                root->axes[3]->axisExpression));
    }
    if (std::string_view(test.id) == "literal-api" ||
        std::string_view(test.id) == "alias-api") {
      const bool wrapper = std::string_view(test.id) == "literal-api";
      REQUIRE(!axis->axisExpression);
      REQUIRE(!axis->having);
      CHECK(axis->axisFunction == wrapper);
      CHECK(axis->axisName == (wrapper ? "0" : "COLUMNS"));
    }
  }
}
}  // namespace mdx_query_axes
