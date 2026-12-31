// Installs the services of the fortran language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "fortran/CoreServices.hpp"
#include "fortran/generated/Fortran/Module.hpp"
#include "fortran/validation/FortranValidator.hpp"

namespace fortran {

void install_core_module(FortranCoreServices& services) {
  fortran::generated::Fortran::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace fortran
