#pragma once

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "sparql/ast.hpp"

namespace sparql {

class SparqlValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;

  void checkBuiltInCall(const ast::BuiltInCall&,
                        cursiv::ValidationAcceptor&) const;
  void checkPrefixesUnique(const ast::Prologue& prologue,
                           cursiv::ValidationAcceptor& accept) const;
  void checkBlankNodeScopes(const ast::Query&, cursiv::ValidationAcceptor&) const;
};

struct SparqlCoreServices;
void register_validation_checks(SparqlCoreServices& services);

}  // namespace sparql
