#pragma once

#include <vector>

#include "cursiv/references/DefaultScopeComputation.hpp"
#include "protobuf/ast.hpp"

namespace protobuf {

// Every message, enum and service is known by its full name, as in
// `package.Message.Nested`.
class ProtobufScopeComputation final : public cursiv::DefaultScopeComputation {
 public:
  using DefaultScopeComputation::DefaultScopeComputation;

  [[nodiscard]] std::vector<cursiv::AstNodeDescription> collectExportedSymbols(
      const cursiv::Document& document,
      const cursiv::CancellationToken& token) const override;

 protected:
  // The full names are all a reference needs, and the rpcs, which hide types.
  void addLocalSymbol(cursiv::AstNode& node, const cursiv::Document& document,
                      cursiv::LocalSymbols::Builder& symbols) const override {
    if (cursiv::ast_cast<ast::Rpc>(&node) != nullptr)
      DefaultScopeComputation::addLocalSymbol(node, document, symbols);
  }
};

}  // namespace protobuf
