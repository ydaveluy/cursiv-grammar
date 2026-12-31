// Installs the services of the vaxscan language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "vaxscan/CoreServices.hpp"
#include "vaxscan/generated/Vaxscan/Module.hpp"
#include "vaxscan/validation/VaxscanValidator.hpp"

namespace vaxscan {

void install_core_module(VaxscanCoreServices& services) {
  vaxscan::generated::Vaxscan::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace vaxscan
