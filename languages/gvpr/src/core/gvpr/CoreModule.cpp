// Installs the services of the gvpr language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "gvpr/CoreServices.hpp"
#include "gvpr/generated/Gvpr/Module.hpp"
#include "gvpr/validation/GvprValidator.hpp"

namespace gvpr {

void install_core_module(GvprCoreServices& services) {
  gvpr::generated::Gvpr::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace gvpr
