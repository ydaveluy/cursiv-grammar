// Installs the services of the pii language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pii/CoreServices.hpp"
#include "pii/generated/Pii/Module.hpp"
#include "pii/validation/PiiValidator.hpp"

namespace pii {

void install_core_module(PiiCoreServices& services) {
  pii::generated::Pii::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pii
