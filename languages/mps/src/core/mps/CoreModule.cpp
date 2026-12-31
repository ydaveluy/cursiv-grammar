// Installs the services of the mps language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "mps/CoreServices.hpp"
#include "mps/generated/Mps/Module.hpp"
#include "mps/references/MpsScopeProvider.hpp"
#include "mps/validation/MpsDocumentValidator.hpp"
#include "mps/validation/MpsValidator.hpp"

namespace mps {

void install_core_module(MpsCoreServices& services) {
  mps::generated::Mps::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<MpsScopeProvider>(services);
  services.documentValidator = std::make_unique<MpsDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace mps
