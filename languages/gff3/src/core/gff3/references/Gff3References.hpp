#pragma once

#include <vector>

#include "cursiv/references/DefaultReferences.hpp"

namespace gff3 {

// The lines that share an `ID` are one feature: they are found and renamed
// together.
class Gff3References final : public cursiv::DefaultReferences {
 public:
  using DefaultReferences::DefaultReferences;

 protected:
  std::vector<const cursiv::AstNode*> getSelfNodes(
      const cursiv::AstNode& node,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace gff3
