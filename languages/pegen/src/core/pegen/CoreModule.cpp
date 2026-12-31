// Installs the services of the pegen language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "pegen/CoreServices.hpp"
#include "pegen/generated/Pegen/Module.hpp"
#include "pegen/references/PegenScopeProvider.hpp"
#include "pegen/validation/PegenDocumentValidator.hpp"
#include "pegen/validation/PegenValidator.hpp"

namespace pegen {

void install_core_module(PegenCoreServices& services) {
  pegen::generated::Pegen::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<PegenScopeProvider>(services);
  services.documentValidator =
      std::make_unique<PegenDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace pegen
