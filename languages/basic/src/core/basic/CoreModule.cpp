// Installs the services of the basic language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "basic/CoreServices.hpp"
#include "basic/generated/Basic/Module.hpp"
#include "basic/references/BasicScopeProvider.hpp"
#include "basic/validation/BasicDocumentValidator.hpp"
#include "basic/validation/BasicValidator.hpp"

namespace basic {

void install_core_module(BasicCoreServices& services) {
  basic::generated::Basic::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<BasicScopeProvider>(services);
  services.documentValidator =
      std::make_unique<BasicDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace basic
