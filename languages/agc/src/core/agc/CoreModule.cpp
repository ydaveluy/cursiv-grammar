// Installs the services of the agc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "agc/CoreServices.hpp"
#include "agc/validation/AgcValidator.hpp"
#include "agc/generated/Agc/Module.hpp"

namespace agc {

void install_core_module(AgcCoreServices& services) {
  agc::generated::Agc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace agc
