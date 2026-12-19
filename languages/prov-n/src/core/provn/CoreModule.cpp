// Installs the services of the provn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "provn/CoreServices.hpp"
#include "provn/generated/ProvN/Module.hpp"
#include "provn/validation/ProvNValidator.hpp"

namespace provn {

void install_core_module(ProvNCoreServices& services) {
  provn::generated::ProvN::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace provn
