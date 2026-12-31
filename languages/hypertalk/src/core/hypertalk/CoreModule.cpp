// Installs the services of the hypertalk language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "hypertalk/CoreServices.hpp"
#include "hypertalk/generated/Hypertalk/Module.hpp"
#include "hypertalk/validation/HypertalkValidator.hpp"

namespace hypertalk {

void install_core_module(HypertalkCoreServices& services) {
  hypertalk::generated::Hypertalk::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace hypertalk
