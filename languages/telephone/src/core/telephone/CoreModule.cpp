// Installs the services of the telephone language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "telephone/CoreServices.hpp"
#include "telephone/generated/Telephone/Module.hpp"
#include "telephone/validation/TelephoneValidator.hpp"

namespace telephone {

void install_core_module(TelephoneCoreServices& services) {
  telephone::generated::Telephone::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace telephone
