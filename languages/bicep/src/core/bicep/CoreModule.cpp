// Installs the services of the bicep language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "bicep/CoreServices.hpp"
#include "bicep/generated/Bicep/Module.hpp"
#include "bicep/references/BicepScopeProvider.hpp"
#include "bicep/validation/BicepDocumentValidator.hpp"
#include "bicep/validation/BicepValidator.hpp"

namespace bicep {

void install_core_module(BicepCoreServices& services) {
  bicep::generated::Bicep::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<BicepScopeProvider>(services);
  services.documentValidator =
      std::make_unique<BicepDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace bicep
