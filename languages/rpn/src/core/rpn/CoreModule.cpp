// Installs the services of the rpn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "rpn/CoreServices.hpp"
#include "rpn/generated/Rpn/Module.hpp"
#include "rpn/validation/RpnValidator.hpp"

namespace rpn {

void install_core_module(RpnCoreServices& services) {
  rpn::generated::Rpn::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace rpn
