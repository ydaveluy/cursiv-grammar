// Installs the services of the corundum language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "corundum/CoreServices.hpp"
#include "corundum/validation/CorundumValidator.hpp"
#include "corundum/generated/Corundum/Module.hpp"

namespace corundum {

void install_core_module(CorundumCoreServices& services) {
  corundum::generated::Corundum::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace corundum
