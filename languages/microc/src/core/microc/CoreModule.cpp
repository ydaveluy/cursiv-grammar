// Installs the services of the microc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "microc/CoreServices.hpp"
#include "microc/generated/Microc/Module.hpp"
#include "microc/validation/MicrocValidator.hpp"

namespace microc {

void install_core_module(MicrocCoreServices& services) {
  microc::generated::Microc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace microc
