// Installs the services of the focal language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "focal/CoreServices.hpp"
#include "focal/generated/Focal/Module.hpp"
#include "focal/validation/FocalValidator.hpp"

namespace focal {

void install_core_module(FocalCoreServices& services) {
  focal::generated::Focal::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace focal
