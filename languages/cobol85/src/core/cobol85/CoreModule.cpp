// Installs the services of the cobol85 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cobol85/CoreServices.hpp"
#include "cobol85/generated/Cobol85/Module.hpp"
#include "cobol85/references/Cobol85ScopeComputation.hpp"
#include "cobol85/references/Cobol85ScopeProvider.hpp"
#include "cobol85/validation/Cobol85DocumentValidator.hpp"
#include "cobol85/validation/Cobol85Validator.hpp"

namespace cobol85 {

void install_core_module(Cobol85CoreServices& services) {
  cobol85::generated::Cobol85::installGeneratedModule(services);
  services.scopeComputation =
      std::make_unique<Cobol85ScopeComputation>(services);
  services.scopeProvider = std::make_unique<Cobol85ScopeProvider>(services);
  services.documentValidator =
      std::make_unique<Cobol85DocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace cobol85
