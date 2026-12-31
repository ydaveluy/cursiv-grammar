// Installs the services of the karel language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "karel/CoreServices.hpp"
#include "karel/generated/Karel/Module.hpp"
#include "karel/references/KarelScopeProvider.hpp"
#include "karel/validation/KarelDocumentValidator.hpp"
#include "karel/validation/KarelValidator.hpp"

namespace karel {

void install_core_module(KarelCoreServices& services) {
  karel::generated::Karel::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<KarelScopeProvider>(services);
  services.documentValidator =
      std::make_unique<KarelDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace karel
