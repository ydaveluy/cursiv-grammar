// Installs the services of the lark language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "lark/CoreServices.hpp"
#include "lark/generated/Lark/Module.hpp"
#include "lark/references/LarkReferences.hpp"
#include "lark/references/LarkScopeComputation.hpp"
#include "lark/references/LarkScopeProvider.hpp"
#include "lark/validation/LarkDocumentValidator.hpp"
#include "lark/validation/LarkValidator.hpp"

namespace lark {

void install_core_module(LarkCoreServices& services) {
  lark::generated::Lark::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<LarkScopeComputation>(services);
  services.scopeProvider = std::make_unique<LarkScopeProvider>(services);
  services.references = std::make_unique<LarkReferences>(services);
  services.documentValidator =
      std::make_unique<LarkDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace lark
