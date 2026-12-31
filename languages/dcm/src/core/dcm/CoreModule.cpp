// Installs the services of the dcm language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "dcm/CoreServices.hpp"
#include "dcm/generated/Dcm/Module.hpp"
#include "dcm/validation/DcmValidator.hpp"

namespace dcm {

void install_core_module(DcmCoreServices& services) {
  dcm::generated::Dcm::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace dcm
