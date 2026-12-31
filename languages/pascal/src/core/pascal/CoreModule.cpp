// Installs the services of the pascal language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "pascal/CoreServices.hpp"
#include "pascal/generated/Pascal/Module.hpp"
#include "pascal/validation/PascalValidator.hpp"

namespace pascal {

void install_core_module(PascalCoreServices& services) {
  pascal::generated::Pascal::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace pascal
