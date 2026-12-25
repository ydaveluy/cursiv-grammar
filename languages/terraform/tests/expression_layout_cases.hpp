#pragma once
#include <string_view>
#include <unordered_set>

#include "cursiv/Check.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/workspace/Document.hpp"
#include "terraform/ast.hpp"
namespace terraform_expression_layout {
template <class Language>
void run(const Language& language) {
  namespace ast = terraform::ast;
  struct Case {
    const char* id;
    const char* source;
    bool valid;
  };
  const Case cases[] = {
      {"paren-binary", "a=(1\n+2)\n", true},
      {"list-binary", "a=[1\n+2]\n", true},
      {"call-binary", "a=f(1\n+2)\n", true},
      {"index-binary", "a=xs[\n1+\n2\n]\n", true},
      {"map-parenthesized-value", "a=[{k=(1\n+2)}]\n", true},
      {"parenthesized-map-value", "a=({k=(1\n+2)})\n", true},
      {"map-list-value", "a={k=[1\n+2]}\n", true},
      {"map-call-value", "a={k=f(1\n+2)}\n", true},
      {"map-item-newlines", "a={\n k=1\n next=2\n}\n", true},
      {"tuple-for-newlines", "a=[for v in\nxs:\nv+\n1]\n", true},
      {"object-for-newlines", "a={for v in\nxs: v=>\nv+\n1}\n", true},
      {"interpolation-newlines", "a=\"${1\n+2}\"\n", true},
      {"directive-newlines", "a=\"%{if 1\n==1}yes%{endif}\"\n", true},
      {"block-comment-binary", "a=1 /*\n*/ + 2\n", true},
      {"block-comment-member", "a=xs /*\n*/ .name\n", true},
      {"block-comment-call", "a=f /*\n*/ (1)\n", true},
      {"block-comment-index", "a=xs /*\n*/ [\n1\n]\n", true},
      {"paren-member", "a=(xs\n.name)\n", true},
      {"paren-full-splat", "a=(xs[\n*\n].name)\n", true},
      {"paren-legacy-splat", "a=(xs.\n*\n.name)\n", true},
      {"index-key-newline", "a=xs[\n0\n]\n", true},
      {"map-key-comment", "a={key /*\n*/ = 1}\n", true},
      {"map-comma-newline", "a={\n key=1,\n next=2\n}\n", true},
      {"map-list-paren-context", "a=({k=[(1\n+2),f(3\n+4)]})\n", true},
      {"before-binary", "a=1\n+2\n", false},
      {"after-binary", "a=1+\n2\n", false},
      {"after-unary", "a=-\n1\n", false},
      {"before-question", "a=1\n?2:3\n", false},
      {"after-question", "a=1?\n2:3\n", false},
      {"after-colon", "a=1?2:\n3\n", false},
      {"before-member", "a=xs\n.name\n", false},
      {"after-dot", "a=xs.\nname\n", false},
      {"before-index", "a=xs\n[0]\n", false},
      {"legacy-index", "a=xs.\n0\n", false},
      {"before-splat", "a=xs\n[*]\n", false},
      {"splat-after-open", "a=xs[\n*]\n", false},
      {"splat-before-close", "a=xs[*\n]\n", false},
      {"legacy-splat", "a=xs.\n*\n", false},
      {"before-call", "a=f\n(1)\n", false},
      {"namespace-call", "a=ns::\nf(1)\n", false},
      {"argument-before-value", "a=\n1\n", false},
      {"argument-before-equals", "a\n=1\n", false},
      {"map-key-before-equals", "a={key\n=1}\n", false},
      {"map-key-before-value", "a={key=\n1}\n", false},
      {"map-reset-in-paren", "a=({k=1\n+2})\n", false},
      {"map-reset-in-list", "a=[{k=1+\n2}]\n", false},
      {"map-reset-in-call", "a=f({k=xs.\nname})\n", false},
      {"line-comment-map", "a={k=1 // c\n+2}\n", false},
      {"line-comment-body", "a=1 #c\n+2\n", false},
      {"block-comment-then-newline", "a=1 /*\n*/\n+2\n", false},
      {"compound-index-member", "a=xs[0]\n.name\n", false},
      {"compound-full-splat", "a=xs[*]\n.name\n", false},
      {"compound-legacy-splat", "a=xs.*\n.name\n", false},
  };
  for (const auto& test : cases) {
    const auto v =
        cursiv::test::validationHelper(language.language, test.source);
    const auto& r = v.document->parseResult;
    bool newline = false;
    for (const auto& d : v.diagnostics)
      newline |= d.code == "terraform.expression-newline";
    REQUIRE(r.accepted);
    REQUIRE(!r.cst().recovered());
    CHECK(r.diagnostics.empty());
    CHECK(test.valid ? v.diagnostics.empty() : newline);
    std::unordered_set<const cursiv::AstNode*> seen;
    CHECK(r.value);
    const auto walk = [&](auto&& self, const cursiv::AstNode& node) {
      const bool unseen = seen.insert(&node).second;
      CHECK(unseen);
      if (!unseen) return;
      language.language.astReflection->visitProperties(
          node, [&](std::string_view, std::uint32_t, cursiv::AstNode& child) {
            CHECK(child.parent == &node);
            CHECK(r.cst().contains(node.cstNodeId, child.cstNodeId));
            self(self, child);
          });
    };
    if (r.value) walk(walk, *r.value);
    REQUIRE(seen.size() == r.nodes().size());
    for (const auto* node : r.nodes()) {
      if (cursiv::ast_cast<ast::AnonSymbolExpr>(node)) {
        const auto marker = r.cst().text(node->cstNodeId);
        REQUIRE(marker.find('*') != marker.npos);
        REQUIRE(marker.find('[') != marker.npos ||
                marker.find('.') != marker.npos);
      }
    }
    if (std::string_view(test.id) == "map-list-paren-context") {
      const auto* file = cursiv::ast_cast<ast::File>(r.value);
      const auto* arg = file && file->items.size() == 1
                            ? cursiv::ast_cast<ast::Argument>(file->items[0])
                            : nullptr;
      const auto* paren =
          arg ? cursiv::ast_cast<ast::ParenthesizedExpr>(arg->value) : nullptr;
      const auto* map =
          paren ? cursiv::ast_cast<ast::MapObj>(paren->value) : nullptr;
      const auto* list =
          map && map->entries.size() == 1
              ? cursiv::ast_cast<ast::List>(map->entries[0]->value)
              : nullptr;
      const auto* inner =
          list && list->items.size() == 2
              ? cursiv::ast_cast<ast::ParenthesizedExpr>(list->items[0])
              : nullptr;
      const auto* call = list && list->items.size() == 2
                             ? cursiv::ast_cast<ast::FuncCall>(list->items[1])
                             : nullptr;
      const auto* sum =
          inner ? cursiv::ast_cast<ast::BinaryExpr>(inner->value) : nullptr;
      const auto* callSum =
          call && call->args.size() == 1
              ? cursiv::ast_cast<ast::BinaryExpr>(call->args[0])
              : nullptr;
      REQUIRE(sum);
      REQUIRE(callSum);
      CHECK(sum->op == ast::Operator::add);
      CHECK(callSum->op == ast::Operator::add);
    }
  }
}
}  // namespace terraform_expression_layout
