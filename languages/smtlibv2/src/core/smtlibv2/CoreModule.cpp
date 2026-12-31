// Installs the services of the smtlibv2 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "smtlibv2/CoreServices.hpp"
#include "smtlibv2/generated/Smtlibv2/Module.hpp"
#include "smtlibv2/validation/Smtlibv2Validator.hpp"

namespace smtlibv2 {

void install_core_module(Smtlibv2CoreServices& services) {
  smtlibv2::generated::Smtlibv2::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace smtlibv2
