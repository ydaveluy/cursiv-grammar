// Installs the services of the apt language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "apt/CoreServices.hpp"
#include "apt/validation/AptValidator.hpp"
#include "apt/generated/Apt/Module.hpp"

namespace apt {

void install_core_module(AptCoreServices& services) {
  apt::generated::Apt::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace apt
