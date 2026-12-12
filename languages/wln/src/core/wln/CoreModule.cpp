// Installs the services of the wln language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "wln/CoreServices.hpp"
#include "wln/validation/WlnValidator.hpp"
#include "wln/generated/Wln/Module.hpp"

namespace wln {

void install_core_module(WlnCoreServices& services) {
  wln::generated::Wln::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace wln
