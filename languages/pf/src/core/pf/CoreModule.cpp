// Installs the services of the pf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "pf/CoreServices.hpp"
#include "pf/generated/Pf/Module.hpp"
#include "pf/references/PfScopeComputation.hpp"
#include "pf/references/PfScopeProvider.hpp"
#include "pf/validation/PfDocumentValidator.hpp"
#include "pf/validation/PfValidator.hpp"

namespace pf {

void install_core_module(PfCoreServices& services) {
  pf::generated::Pf::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<PfScopeComputation>(services);
  services.scopeProvider = std::make_unique<PfScopeProvider>(services);
  services.documentValidator = std::make_unique<PfDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace pf
