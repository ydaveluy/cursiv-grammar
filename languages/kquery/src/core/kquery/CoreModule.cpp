// Installs the services of the kquery language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "kquery/CoreServices.hpp"
#include "kquery/generated/Kquery/Module.hpp"
#include "kquery/references/KqueryScopeComputation.hpp"
#include "kquery/references/KqueryScopeProvider.hpp"
#include "kquery/validation/KqueryValidator.hpp"

namespace kquery {

void install_core_module(KqueryCoreServices& services) {
  kquery::generated::Kquery::installGeneratedModule(services);
  services.scopeComputation =
      std::make_unique<KqueryScopeComputation>(services);
  services.scopeProvider = std::make_unique<KqueryScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace kquery
