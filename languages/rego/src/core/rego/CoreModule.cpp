// Installs the services of the rego language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "rego/CoreServices.hpp"
#include "rego/generated/Rego/Module.hpp"
#include "rego/validation/RegoValidator.hpp"

namespace rego {

void install_core_module(RegoCoreServices& services) {
  rego::generated::Rego::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace rego
