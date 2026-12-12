// Installs the services of the orwell language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "orwell/CoreServices.hpp"
#include "orwell/validation/OrwellValidator.hpp"
#include "orwell/generated/Orwell/Module.hpp"

namespace orwell {

void install_core_module(OrwellCoreServices& services) {
  orwell::generated::Orwell::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace orwell
