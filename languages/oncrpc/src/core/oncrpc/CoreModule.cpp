// Installs the services of the oncrpc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "oncrpc/CoreServices.hpp"
#include "oncrpc/generated/Oncrpc/Module.hpp"
#include "oncrpc/references/OncrpcScopeComputation.hpp"
#include "oncrpc/references/OncrpcScopeProvider.hpp"
#include "oncrpc/validation/OncrpcDocumentValidator.hpp"
#include "oncrpc/validation/OncrpcValidator.hpp"

namespace oncrpc {

void install_core_module(OncrpcCoreServices& services) {
  oncrpc::generated::Oncrpc::installGeneratedModule(services);
  services.scopeComputation =
      std::make_unique<OncrpcScopeComputation>(services);
  services.scopeProvider = std::make_unique<OncrpcScopeProvider>(services);
  services.documentValidator =
      std::make_unique<OncrpcDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace oncrpc
