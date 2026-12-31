// Installs the services of the limbo language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "limbo/CoreServices.hpp"
#include "limbo/generated/Limbo/Module.hpp"
#include "limbo/validation/LimboValidator.hpp"

namespace limbo {

void install_core_module(LimboCoreServices& services) {
  limbo::generated::Limbo::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace limbo
