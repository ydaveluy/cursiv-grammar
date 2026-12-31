#pragma once

#include <vector>

#include "cursiv/references/DefaultReferences.hpp"

namespace bison {

// Several places may declare one symbol, such as `%token` then `%left`: they
// are found and renamed together.
class BisonReferences final : public cursiv::DefaultReferences {
 public:
  using DefaultReferences::DefaultReferences;

 protected:
  std::vector<const cursiv::AstNode*> getSelfNodes(
      const cursiv::AstNode& node,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace bison
