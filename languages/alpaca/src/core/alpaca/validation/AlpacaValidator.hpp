// Semantic checks keep the unbounded numeric lexemes in the AST.
#pragma once

#include "alpaca/ast.hpp"
#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"

namespace alpaca {

class AlpacaValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
  void checkAdjacency(const ast::AdjacencyPred& node,
                      cursiv::ValidationAcceptor& accept) const;
};

struct AlpacaCoreServices;
void register_validation_checks(AlpacaCoreServices& services);

}  // namespace alpaca
