// Installs the services of the dif language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "dif/CoreServices.hpp"
#include "dif/generated/Dif/Module.hpp"
#include "dif/validation/DifValidator.hpp"

namespace dif {

void install_core_module(DifCoreServices& services) {
  dif::generated::Dif::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace dif
