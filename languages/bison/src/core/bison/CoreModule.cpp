// Installs the services of the bison language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "bison/CoreServices.hpp"
#include "bison/validation/BisonValidator.hpp"
#include "bison/generated/Bison/Module.hpp"

namespace bison {

void install_core_module(BisonCoreServices& services) {
  bison::generated::Bison::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace bison
