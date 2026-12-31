#pragma once

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "javacc/ast.hpp"

namespace javacc {

class JavaccScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

 protected:
  // `<NAME>` alone in an expansion takes no private or non-TOKEN label.
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    const cursiv::AstNode* const site = reference.container;
    const auto* const token = cursiv::ast_cast<ast::ComplexRegex>(target.node);
    // A call just after a token is completed inside it, on productions.
    if (!token || !cursiv::ast_cast<ast::ExpansionRegexUnit>(site->parent))
      return true;
    // A label written in an expansion has no production of its own.
    const auto* const spec = cursiv::ast_cast<ast::RegexprSpec>(token->parent);
    return !token->isPrivate &&
           (!spec ||
            cursiv::ast_cast<ast::RegularExprProduction>(spec->parent)->kind ==
                "TOKEN");
  }
  // A file sees its own names only.
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace javacc
