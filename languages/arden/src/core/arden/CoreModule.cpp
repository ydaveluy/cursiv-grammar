// Installs the services of the arden language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "arden/CoreServices.hpp"
#include "arden/validation/ArdenValidator.hpp"
#include "arden/generated/Arden/Module.hpp"

namespace arden {

void install_core_module(ArdenCoreServices& services) {
  arden::generated::Arden::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace arden
