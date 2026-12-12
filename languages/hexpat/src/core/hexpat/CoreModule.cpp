// Installs the services of the hexpat language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "hexpat/CoreServices.hpp"
#include "hexpat/validation/HexpatValidator.hpp"
#include "hexpat/generated/Hexpat/Module.hpp"

namespace hexpat {

void install_core_module(HexpatCoreServices& services) {
  hexpat::generated::Hexpat::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace hexpat
