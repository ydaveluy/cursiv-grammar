// Installs the services of the acme language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "acme/CoreServices.hpp"
#include "acme/validation/AcmeValidator.hpp"
#include "acme/generated/Acme/Module.hpp"

namespace acme {

void install_core_module(AcmeCoreServices& services) {
  acme::generated::Acme::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace acme
