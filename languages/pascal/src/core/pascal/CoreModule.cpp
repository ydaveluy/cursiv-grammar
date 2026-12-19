// Installs the services of the pascal language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pascal/CoreServices.hpp"
#include "pascal/generated/Pascal/Module.hpp"
#include "pascal/validation/PascalValidator.hpp"

namespace pascal {

void install_core_module(PascalCoreServices& services) {
  pascal::generated::Pascal::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pascal
