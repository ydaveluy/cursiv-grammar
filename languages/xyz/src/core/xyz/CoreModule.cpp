// Installs the services of the xyz language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "xyz/CoreServices.hpp"
#include "xyz/generated/Xyz/Module.hpp"
#include "xyz/validation/XyzValidator.hpp"

namespace xyz {

void install_core_module(XyzCoreServices& services) {
  xyz::generated::Xyz::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace xyz
