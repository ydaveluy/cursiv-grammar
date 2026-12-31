// Installs the services of the rfc822 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "rfc822/CoreServices.hpp"
#include "rfc822/generated/Rfc822/Module.hpp"
#include "rfc822/validation/Rfc822Validator.hpp"

namespace rfc822 {

void install_core_module(Rfc822CoreServices& services) {
  rfc822::generated::Rfc822::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace rfc822
