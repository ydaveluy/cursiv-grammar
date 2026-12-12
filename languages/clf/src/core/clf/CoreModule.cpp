// Installs the services of the clf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "clf/CoreServices.hpp"
#include "clf/validation/ClfValidator.hpp"
#include "clf/generated/Clf/Module.hpp"

namespace clf {

void install_core_module(ClfCoreServices& services) {
  clf::generated::Clf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace clf
