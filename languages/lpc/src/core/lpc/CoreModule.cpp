// Installs the services of the lpc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "lpc/CoreServices.hpp"
#include "lpc/generated/Lpc/Module.hpp"
#include "lpc/validation/LpcValidator.hpp"

namespace lpc {

void install_core_module(LpcCoreServices& services) {
  lpc::generated::Lpc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace lpc
