// Installs the services of the romannumerals language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "romannumerals/CoreServices.hpp"
#include "romannumerals/generated/Romannumerals/Module.hpp"
#include "romannumerals/validation/RomannumeralsValidator.hpp"

namespace romannumerals {

void install_core_module(RomannumeralsCoreServices& services) {
  romannumerals::generated::Romannumerals::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace romannumerals
