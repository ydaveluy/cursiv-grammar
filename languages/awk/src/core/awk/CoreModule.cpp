// Installs the services of the awk language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "awk/CoreServices.hpp"
#include "awk/generated/Awk/Module.hpp"
#include "awk/validation/AwkValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace awk {

void install_core_module(AwkCoreServices& services) {
  awk::generated::Awk::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace awk
