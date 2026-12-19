// Installs the services of the sapf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "sapf/CoreServices.hpp"
#include "sapf/generated/Sapf/Module.hpp"
#include "sapf/validation/SapfValidator.hpp"

namespace sapf {

void install_core_module(SapfCoreServices& services) {
  sapf::generated::Sapf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace sapf
