#pragma once

#include <string_view>

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/workspace/Document.hpp"
#include "lark/ast.hpp"

namespace lark {

// Whether `name` is spelled as a terminal, such as `_NL`.
inline bool terminalName(std::string_view name) {
  if (name.starts_with('_')) name.remove_prefix(1);
  return !name.empty() && name.front() >= 'A' && name.front() <= 'Z';
}

class LarkScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

  // `%override` replaces the other declarations of its name.
  [[nodiscard]] const cursiv::AstNodeDescription* getScopeEntry(
      const cursiv::ReferenceInfo& reference,
      std::string_view name) const override {
    const cursiv::AstNodeDescription* found = nullptr;
    (void)visitScopeEntries(
        reference, name, [&](const cursiv::AstNodeDescription& entry) {
          const auto* const parent = entry.node->parent;
          // The last `%override` of a name wins.
          if (!found || cursiv::ast_cast<ast::OverrideStmt>(parent))
            found = &entry;
          // A template parameter hides every other declaration.
          return !cursiv::ast_cast<ast::Declaration>(parent);
        });
    return found;
  }

 protected:
  // A terminal and `%ignore` take terminals only, parameters aside.
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override {
    for (const auto* node = reference.container; node; node = node->parent) {
      const auto* const declaration = cursiv::ast_cast<ast::Declaration>(node);
      if (declaration && !declaration->terminal) break;
      if (declaration || cursiv::ast_cast<ast::IgnoreStmt>(node)) {
        if (const auto* const other =
                cursiv::ast_cast<ast::Declaration>(target.node))
          return other->terminal;
        // A parameter of the declaration itself is checked on its own.
        return cursiv::ast_cast<ast::Declaration>(target.node->parent) ||
               terminalName(target.name);
      }
    }
    return true;
  }

  // A file sees its own names only: `%import` lists what it takes from others.
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }
};

}  // namespace lark
