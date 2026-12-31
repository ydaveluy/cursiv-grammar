// Installs the services of the wat language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "wat/CoreServices.hpp"
#include "wat/generated/Wat/Module.hpp"
#include "wat/references/WatScopeComputation.hpp"
#include "wat/references/WatScopeProvider.hpp"
#include "wat/validation/WatDocumentValidator.hpp"
#include "wat/validation/WatValidator.hpp"

namespace wat {

void install_core_module(WatCoreServices& services) {
  wat::generated::Wat::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<WatScopeComputation>(services);
  services.scopeProvider = std::make_unique<WatScopeProvider>(services);
  services.documentValidator = std::make_unique<WatDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace wat
