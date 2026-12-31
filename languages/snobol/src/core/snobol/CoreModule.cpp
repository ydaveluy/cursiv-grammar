// Installs the services of the snobol language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "snobol/CoreServices.hpp"
#include "snobol/generated/Snobol/Module.hpp"
#include "snobol/references/SnobolScopeProvider.hpp"
#include "snobol/validation/SnobolDocumentValidator.hpp"
#include "snobol/validation/SnobolValidator.hpp"

namespace snobol {

void install_core_module(SnobolCoreServices& services) {
  snobol::generated::Snobol::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<SnobolScopeProvider>(services);
  services.documentValidator =
      std::make_unique<SnobolDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace snobol
