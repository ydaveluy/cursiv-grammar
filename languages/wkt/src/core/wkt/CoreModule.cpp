// Installs the services of the wkt language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "wkt/CoreServices.hpp"
#include "wkt/generated/Wkt/Module.hpp"
#include "wkt/validation/WktValidator.hpp"

namespace wkt {

void install_core_module(WktCoreServices& services) {
  wkt::generated::Wkt::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace wkt
