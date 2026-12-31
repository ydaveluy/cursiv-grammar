// Installs the services of the wktcrsv1 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "wktcrsv1/CoreServices.hpp"
#include "wktcrsv1/generated/WktCrsV1/Module.hpp"
#include "wktcrsv1/validation/WktCrsV1Validator.hpp"

namespace wktcrsv1 {

void install_core_module(WktCrsV1CoreServices& services) {
  wktcrsv1::generated::WktCrsV1::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace wktcrsv1
