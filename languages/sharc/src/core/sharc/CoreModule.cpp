// Installs the services of the sharc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "sharc/CoreServices.hpp"
#include "sharc/generated/Sharc/Module.hpp"
#include "sharc/validation/SharcValidator.hpp"

namespace sharc {

void install_core_module(SharcCoreServices& services) {
  sharc::generated::Sharc::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace sharc
