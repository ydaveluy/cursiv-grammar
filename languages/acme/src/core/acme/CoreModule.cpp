// Installs the services of the acme language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "acme/CoreServices.hpp"
#include "acme/generated/Acme/Module.hpp"
#include "acme/validation/AcmeValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace acme {

void install_core_module(AcmeCoreServices& services) {
  acme::generated::Acme::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace acme
