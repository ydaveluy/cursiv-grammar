// Installs the services of the modula2pim4 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "modula2pim4/CoreServices.hpp"
#include "modula2pim4/generated/Modula2pim4/Module.hpp"
#include "modula2pim4/validation/Modula2pim4Validator.hpp"

namespace modula2pim4 {

void install_core_module(Modula2pim4CoreServices& services) {
  modula2pim4::generated::Modula2pim4::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace modula2pim4
