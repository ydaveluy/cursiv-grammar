// Installs the services of the less language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "less/CoreServices.hpp"
#include "less/generated/Less/Module.hpp"
#include "less/validation/LessValidator.hpp"

namespace less {

void install_core_module(LessCoreServices& services) {
  less::generated::Less::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace less
