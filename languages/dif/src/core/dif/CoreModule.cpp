// Installs the services of the dif language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "dif/CoreServices.hpp"
#include "dif/validation/DifValidator.hpp"
#include "dif/generated/Dif/Module.hpp"

namespace dif {

void install_core_module(DifCoreServices& services) {
  dif::generated::Dif::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace dif
