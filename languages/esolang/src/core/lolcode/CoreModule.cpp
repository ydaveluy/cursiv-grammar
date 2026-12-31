// Installs the services of the lolcode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "lolcode/CoreServices.hpp"
#include "lolcode/generated/Lolcode/Module.hpp"
#include "lolcode/references/LolcodeScopeProvider.hpp"
#include "lolcode/validation/LolcodeDocumentValidator.hpp"
#include "lolcode/validation/LolcodeValidator.hpp"

namespace lolcode {

void install_core_module(LolcodeCoreServices& services) {
  lolcode::generated::Lolcode::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<LolcodeScopeProvider>(services);
  services.documentValidator =
      std::make_unique<LolcodeDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace lolcode
