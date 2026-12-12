// Installs the services of the sici language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "sici/CoreServices.hpp"
#include "sici/validation/SiciValidator.hpp"
#include "sici/generated/Sici/Module.hpp"

namespace sici {

void install_core_module(SiciCoreServices& services) {
  sici::generated::Sici::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace sici
