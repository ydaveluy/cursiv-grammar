// Installs the services of the gql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "gql/CoreServices.hpp"
#include "gql/generated/Gql/Module.hpp"
#include "gql/validation/GqlValidator.hpp"

namespace gql {

void install_core_module(GqlCoreServices& services) {
  gql::generated::Gql::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace gql
