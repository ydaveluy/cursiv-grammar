// Installs the services of the metamath language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "metamath/CoreServices.hpp"
#include "metamath/generated/Metamath/Module.hpp"
#include "metamath/references/MetamathScopeComputation.hpp"
#include "metamath/references/MetamathScopeProvider.hpp"
#include "metamath/validation/MetamathDocumentValidator.hpp"
#include "metamath/validation/MetamathValidator.hpp"

namespace metamath {

void install_core_module(MetamathCoreServices& services) {
  metamath::generated::Metamath::installGeneratedModule(services);
  services.scopeComputation =
      std::make_unique<MetamathScopeComputation>(services);
  services.scopeProvider = std::make_unique<MetamathScopeProvider>(services);
  services.documentValidator =
      std::make_unique<MetamathDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace metamath
