#pragma once

#include <vector>

#include "cursiv/references/DefaultReferences.hpp"

namespace lark {

// Several places may define one name, such as `%import` then `%extend`: they
// are found and renamed together.
class LarkReferences final : public cursiv::DefaultReferences {
 public:
  using DefaultReferences::DefaultReferences;

 protected:
  std::vector<const cursiv::AstNode*> getSelfNodes(
      const cursiv::AstNode& node,
      const cursiv::CancellationToken& token) const override;
};

}  // namespace lark
