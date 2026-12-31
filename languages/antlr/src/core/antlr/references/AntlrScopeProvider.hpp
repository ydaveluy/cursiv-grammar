#pragma once

#include <vector>

#include "antlr/ast.hpp"
#include "cursiv/references/DefaultScopeProvider.hpp"

namespace antlr {

// A name links to its own grammar first, then, for a token, to those that
// `tokenVocab` reaches, then to the imported ones, last to the built-in names.
class AntlrScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  using DefaultScopeProvider::DefaultScopeProvider;

  // The grammars a reference takes names from, its own first, and whether the
  // workspace holds them all.
  struct Reach {
    std::vector<const ast::Grammar*> grammars;
    bool complete = true;
  };
  [[nodiscard]] Reach reach(const cursiv::ReferenceInfo& reference) const;

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
  bool visitGlobalScope(
      const cursiv::ReferenceInfo& reference, const cursiv::NameQuery& query,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)> visitor)
      const override;

 private:
  // Adds `grammar` to `reach`, then its `tokenVocab` for a token, then what it
  // imports.
  void follow(const cursiv::ReferenceInfo& reference,
              const ast::Grammar& grammar, bool token, Reach& reach) const;
};

}  // namespace antlr
