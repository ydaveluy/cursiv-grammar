// Installs the services of the sici language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "sici/CoreServices.hpp"
#include "sici/generated/Sici/Module.hpp"
#include "sici/validation/SiciValidator.hpp"

namespace sici {

void install_core_module(SiciCoreServices& services) {
  sici::generated::Sici::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace sici
