// Installs the services of the flowmatic language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "flowmatic/CoreServices.hpp"
#include "flowmatic/generated/Flowmatic/Module.hpp"
#include "flowmatic/references/FlowmaticScopeComputation.hpp"
#include "flowmatic/references/FlowmaticScopeProvider.hpp"
#include "flowmatic/validation/FlowmaticDocumentValidator.hpp"
#include "flowmatic/validation/FlowmaticValidator.hpp"

namespace flowmatic {

void install_core_module(FlowmaticCoreServices& services) {
  flowmatic::generated::Flowmatic::installGeneratedModule(services);
  services.scopeComputation =
      std::make_unique<FlowmaticScopeComputation>(services);
  services.scopeProvider = std::make_unique<FlowmaticScopeProvider>(services);
  services.documentValidator =
      std::make_unique<FlowmaticDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace flowmatic
