#pragma once

#include "bicep/ast.hpp"
#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/syntax-tree/ReferenceInfo.hpp"
#include "cursiv/workspace/AstNodeDescription.hpp"

namespace bicep {

// A file sees its own names only. The collection of a loop does not see the
// loop's variables, nor the body of a `func` a parameter or module of the file.
class BicepScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    const auto* const loop =
        cursiv::ast_cast<ast::ForExpr>(target.node->parent);
    const bool outer = cursiv::ast_cast<ast::ParameterDecl>(target.node) ||
                       cursiv::ast_cast<ast::ModuleDecl>(target.node);
    if (!loop && !outer) return true;
    for (const cursiv::AstNode* node = reference.container; node;
         node = node->parent) {
      if (loop && node->parent == loop) return node != loop->collection;
      if (outer && cursiv::ast_cast<ast::FunctionDecl>(node)) return false;
    }
    return true;
  }
};

}  // namespace bicep
