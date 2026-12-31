// Installs the services of the clf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "clf/CoreServices.hpp"
#include "clf/generated/Clf/Module.hpp"
#include "clf/validation/ClfValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace clf {

void install_core_module(ClfCoreServices& services) {
  clf::generated::Clf::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace clf
