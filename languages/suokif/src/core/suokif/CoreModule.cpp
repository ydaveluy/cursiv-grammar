// Installs the services of the suokif language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "suokif/CoreServices.hpp"
#include "suokif/generated/Suokif/Module.hpp"
#include "suokif/validation/SuokifValidator.hpp"

namespace suokif {

void install_core_module(SuokifCoreServices& services) {
  suokif::generated::Suokif::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace suokif
