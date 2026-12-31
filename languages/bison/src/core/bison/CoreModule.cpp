// Installs the services of the bison language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "bison/CoreServices.hpp"
#include "bison/generated/Bison/Module.hpp"
#include "bison/references/BisonReferences.hpp"
#include "bison/references/BisonScopeComputation.hpp"
#include "bison/references/BisonScopeProvider.hpp"
#include "bison/validation/BisonDocumentValidator.hpp"
#include "bison/validation/BisonValidator.hpp"

namespace bison {

void install_core_module(BisonCoreServices& services) {
  bison::generated::Bison::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<BisonScopeComputation>(services);
  services.scopeProvider = std::make_unique<BisonScopeProvider>(services);
  services.references = std::make_unique<BisonReferences>(services);
  services.documentValidator =
      std::make_unique<BisonDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace bison
