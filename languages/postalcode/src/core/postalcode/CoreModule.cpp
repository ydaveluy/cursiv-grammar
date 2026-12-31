// Installs the services of the postalcode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "postalcode/CoreServices.hpp"
#include "postalcode/generated/Postalcode/Module.hpp"
#include "postalcode/validation/PostalcodeValidator.hpp"

namespace postalcode {

void install_core_module(PostalcodeCoreServices& services) {
  postalcode::generated::Postalcode::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace postalcode
