// Installs the services of the bdf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "bdf/CoreServices.hpp"
#include "bdf/generated/Bdf/Module.hpp"
#include "bdf/validation/BdfValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace bdf {

void install_core_module(BdfCoreServices& services) {
  bdf::generated::Bdf::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace bdf
