// Installs the services of the szf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "szf/CoreServices.hpp"
#include "szf/generated/Szf/Module.hpp"
#include "szf/validation/SzfValidator.hpp"

namespace szf {

void install_core_module(SzfCoreServices& services) {
  szf::generated::Szf::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace szf
