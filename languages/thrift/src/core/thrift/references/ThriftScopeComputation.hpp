#pragma once

#include <vector>

#include "cursiv/references/DefaultScopeComputation.hpp"

namespace thrift {

// The value of an enum is `Enum.VALUE` in its own file. Other files write the
// name of that file first: `shared.Type`, `shared.Enum.VALUE`.
class ThriftScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

  [[nodiscard]] std::vector<cursiv::AstNodeDescription> collectExportedSymbols(
      const cursiv::Document& document,
      const cursiv::CancellationToken& token) const override;

 protected:
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override;
};

}  // namespace thrift
