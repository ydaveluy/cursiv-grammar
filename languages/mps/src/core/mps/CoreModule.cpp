// Installs the services of the mps language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "mps/CoreServices.hpp"
#include "mps/validation/MpsValidator.hpp"
#include "mps/generated/Mps/Module.hpp"

namespace mps {

void install_core_module(MpsCoreServices& services) {
  mps::generated::Mps::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace mps
