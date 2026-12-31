// Installs the services of the refal language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "refal/CoreServices.hpp"
#include "refal/generated/Refal/Module.hpp"
#include "refal/references/RefalScopeComputation.hpp"
#include "refal/references/RefalScopeProvider.hpp"
#include "refal/validation/RefalValidator.hpp"

namespace refal {

void install_core_module(RefalCoreServices& services) {
  refal::generated::Refal::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<RefalScopeComputation>(services);
  services.scopeProvider = std::make_unique<RefalScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace refal
