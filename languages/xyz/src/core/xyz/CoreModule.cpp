// Installs the services of the xyz language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "xyz/CoreServices.hpp"
#include "xyz/validation/XyzValidator.hpp"
#include "xyz/generated/Xyz/Module.hpp"

namespace xyz {

void install_core_module(XyzCoreServices& services) {
  xyz::generated::Xyz::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace xyz
