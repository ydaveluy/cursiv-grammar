// Installs the services of the fortran language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "fortran/CoreServices.hpp"
#include "fortran/validation/FortranValidator.hpp"
#include "fortran/generated/Fortran/Module.hpp"

namespace fortran {

void install_core_module(FortranCoreServices& services) {
  fortran::generated::Fortran::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace fortran
