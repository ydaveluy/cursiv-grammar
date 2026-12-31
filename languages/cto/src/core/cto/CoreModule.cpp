// Installs the services of the cto language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cto/CoreServices.hpp"
#include "cto/generated/Cto/Module.hpp"
#include "cto/references/CtoScopeComputation.hpp"
#include "cto/references/CtoScopeProvider.hpp"
#include "cto/validation/CtoDocumentValidator.hpp"
#include "cto/validation/CtoValidator.hpp"

namespace cto {

void install_core_module(CtoCoreServices& services) {
  cto::generated::Cto::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<CtoScopeComputation>(services);
  services.scopeProvider = std::make_unique<CtoScopeProvider>(services);
  services.documentValidator = std::make_unique<CtoDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace cto
