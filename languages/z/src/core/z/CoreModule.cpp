// Installs the services of the z language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "z/CoreServices.hpp"
#include "z/generated/Z/Module.hpp"
#include "z/validation/ZValidator.hpp"

namespace z {

void install_core_module(ZCoreServices& services) {
  z::generated::Z::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace z
