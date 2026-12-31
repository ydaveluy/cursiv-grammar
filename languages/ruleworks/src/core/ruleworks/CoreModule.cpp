// Installs the services of the ruleworks language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "ruleworks/CoreServices.hpp"
#include "ruleworks/generated/Ruleworks/Module.hpp"
#include "ruleworks/validation/RuleworksValidator.hpp"

namespace ruleworks {

void install_core_module(RuleworksCoreServices& services) {
  ruleworks::generated::Ruleworks::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace ruleworks
