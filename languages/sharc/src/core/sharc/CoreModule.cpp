// Installs the services of the sharc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "sharc/CoreServices.hpp"
#include "sharc/validation/SharcValidator.hpp"
#include "sharc/generated/Sharc/Module.hpp"

namespace sharc {

void install_core_module(SharcCoreServices& services) {
  sharc::generated::Sharc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace sharc
