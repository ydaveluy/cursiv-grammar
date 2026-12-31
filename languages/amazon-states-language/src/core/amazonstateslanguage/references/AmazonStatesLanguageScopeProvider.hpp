// Which state a `Next`, `Default` or `StartAt` can name.
#pragma once

#include "amazonstateslanguage/ast.hpp"
#include "cursiv/references/DefaultScopeProvider.hpp"

namespace amazonstateslanguage {

class AmazonStatesLanguageScopeProvider final
    : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  // Only the states of the nearest `States` object, never of an outer one.
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    const cursiv::AstNode* machine = reference.container;
    while (machine && !cursiv::ast_cast<ast::Program>(machine))
      machine = machine->parent;
    return target.node->parent == machine;
  }

  // A file sees its own names only.
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace amazonstateslanguage
