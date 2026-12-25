#include "c/references/CScopeComputation.hpp"

#include "c/ast.hpp"
#include "cursiv/references/NameProvider.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"

namespace c {

namespace {

const cursiv::AstNode* enclosing_function(const cursiv::AstNode* node) {
  while (node != nullptr &&
         cursiv::ast_cast<const ast::FunctionDef>(node) == nullptr)
    node = node->parent;
  return node;
}

}  // namespace

void CScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  const cursiv::AstNode* container = node.parent;
  if (cursiv::ast_cast<const ast::Label>(&node) != nullptr) {
    if (const cursiv::AstNode* const fn = enclosing_function(node.parent);
        fn != nullptr)
      container = fn;
  }
  if (container == nullptr || container == &document) return;
  if (const auto name = services.nameProvider->getName(node);
      name && !name->empty())
    symbols.add(container, cursiv::describe(node, *name, document.id));
}

}  // namespace c
