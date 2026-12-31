// Installs the services of the cayenne language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cayenne/CoreServices.hpp"
#include "cayenne/generated/Cayenne/Module.hpp"
#include "cayenne/validation/CayenneValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace cayenne {

void install_core_module(CayenneCoreServices& services) {
  cayenne::generated::Cayenne::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace cayenne
