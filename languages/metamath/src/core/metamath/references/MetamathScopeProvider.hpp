#pragma once

#include <unordered_map>

#include "cursiv/references/DefaultScopeProvider.hpp"
#include "cursiv/utils/DocumentCache.hpp"

namespace metamath {

// A name is used after its declaration, in the same file. A `$v`, `$f` or `$e`
// of a block ends with it, the tag of a step with its proof. The target of a
// step may also name a closed hypothesis, or the theorem that holds the proof.
class MetamathScopeProvider final : public cursiv::DefaultScopeProvider {
 public:
  explicit MetamathScopeProvider(const cursiv::CoreServices& services)
      : DefaultScopeProvider(services),
        _ends(shared, cursiv::DocumentState::Linked) {}

 protected:
  bool isVisible(const cursiv::ReferenceInfo& reference,
                 const cursiv::AstNodeDescription& target) const override;
  bool visitGlobalScope(
      const cursiv::ReferenceInfo&, const cursiv::NameQuery&,
      cursiv::FunctionRef<bool(const cursiv::AstNodeDescription&)>)
      const override {
    return true;
  }

 private:
  // Where the block of each declaration that stands in one closes.
  using Ends = std::unordered_map<const cursiv::AstNode*, cursiv::NodeId>;

  static Ends blockEnds(const cursiv::Document& document);

  cursiv::DocumentCache<Ends> _ends;
};

}  // namespace metamath
