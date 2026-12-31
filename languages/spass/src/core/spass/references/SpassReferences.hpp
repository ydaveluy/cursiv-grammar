#pragma once

#include <vector>

#include "cursiv/references/DefaultReferences.hpp"

namespace spass {

// A name listed as a predicate and as a sort is one symbol: it is found and
// renamed in both places.
class SpassReferences final : public cursiv::DefaultReferences {
 public:
  using DefaultReferences::DefaultReferences;

 protected:
  std::vector<const cursiv::AstNode*> getSelfNodes(
      const cursiv::AstNode& node,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace spass
