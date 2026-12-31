// Installs the services of the apt language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "apt/CoreServices.hpp"
#include "apt/generated/Apt/Module.hpp"
#include "apt/validation/AptValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace apt {

void install_core_module(AptCoreServices& services) {
  apt::generated::Apt::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace apt
