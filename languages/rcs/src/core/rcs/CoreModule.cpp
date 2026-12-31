// Installs the services of the rcs language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "rcs/CoreServices.hpp"
#include "rcs/generated/Rcs/Module.hpp"
#include "rcs/references/RcsScopeProvider.hpp"
#include "rcs/validation/RcsDocumentValidator.hpp"
#include "rcs/validation/RcsValidator.hpp"

namespace rcs {

void install_core_module(RcsCoreServices& services) {
  rcs::generated::Rcs::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<RcsScopeProvider>(services);
  services.documentValidator = std::make_unique<RcsDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace rcs
