// Installs the services of the pest language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "pest/CoreServices.hpp"
#include "pest/generated/Pest/Module.hpp"
#include "pest/references/PestScopeProvider.hpp"
#include "pest/validation/PestValidator.hpp"

namespace pest {

void install_core_module(PestCoreServices& services) {
  pest::generated::Pest::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<PestScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace pest
