// Installs the services of the provn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "provn/CoreServices.hpp"
#include "provn/generated/ProvN/Module.hpp"
#include "provn/references/ProvNScopeProvider.hpp"
#include "provn/validation/ProvNDocumentValidator.hpp"
#include "provn/validation/ProvNValidator.hpp"

namespace provn {

void install_core_module(ProvNCoreServices& services) {
  provn::generated::ProvN::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<ProvNScopeProvider>(services);
  services.documentValidator =
      std::make_unique<ProvNDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace provn
