// Installs the services of the jam language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "jam/CoreServices.hpp"
#include "jam/generated/Jam/Module.hpp"
#include "jam/validation/JamValidator.hpp"

namespace jam {

void install_core_module(JamCoreServices& services) {
  jam::generated::Jam::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace jam
