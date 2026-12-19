// Installs the services of the wren language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "wren/CoreServices.hpp"
#include "wren/generated/Wren/Module.hpp"
#include "wren/validation/WrenValidator.hpp"

namespace wren {

void install_core_module(WrenCoreServices& services) {
  wren::generated::Wren::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace wren
