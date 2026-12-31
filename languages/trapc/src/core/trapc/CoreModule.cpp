// Installs the services of the trapc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "trapc/CoreServices.hpp"
#include "trapc/generated/Trapc/Module.hpp"
#include "trapc/validation/TrapcValidator.hpp"

namespace trapc {

void install_core_module(TrapcCoreServices& services) {
  trapc::generated::Trapc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace trapc
