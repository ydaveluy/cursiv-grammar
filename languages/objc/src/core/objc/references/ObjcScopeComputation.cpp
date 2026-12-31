#include "objc/references/ObjcScopeComputation.hpp"

#include <string_view>

#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/LocalSymbols.hpp"
#include "objc/ast.hpp"

namespace objc {

namespace {

// Whether `block` opens with a `__label__` declaration of `name`.
bool declaresLabel(const ast::CompoundStmt& block, std::string_view name) {
  for (const auto* const item : block.items) {
    const auto* const declaration =
        cursiv::ast_cast<const ast::Declaration>(item);
    if (declaration == nullptr) return false;
    const auto& types = declaration->specifiers->types;
    const auto* const type =
        types.empty() ? nullptr
                      : cursiv::ast_cast<const ast::ClassRef>(types.front());
    if (type == nullptr || type->name != "__label__") return false;
    for (const auto* const declared : declaration->declarators)
      if (declared->declarator->name == name) return true;
  }
  return false;
}

}  // namespace

bool isFunctionBody(const cursiv::AstNode& node) {
  return cursiv::ast_cast<const ast::FunctionDef>(&node) != nullptr ||
         cursiv::ast_cast<const ast::MethodDef>(&node) != nullptr ||
         cursiv::ast_cast<const ast::BlockExpr>(&node) != nullptr;
}

void ObjcScopeComputation::addLocalSymbol(
    cursiv::AstNode& node, const cursiv::Document& document,
    cursiv::LocalSymbols::Builder& symbols) const {
  const auto* const label = cursiv::ast_cast<const ast::Label>(&node);
  if (label == nullptr || label->name.empty()) {
    DefaultScopeComputation::addLocalSymbol(node, document, symbols);
    return;
  }
  const cursiv::AstNode* container = node.parent;
  while (container->parent != nullptr && !isFunctionBody(*container)) {
    const auto* const block =
        cursiv::ast_cast<const ast::CompoundStmt>(container);
    if (block != nullptr && declaresLabel(*block, label->name)) break;
    container = container->parent;
  }
  symbols.add(container, cursiv::describe(node, label->name, document.id));
}

}  // namespace objc
