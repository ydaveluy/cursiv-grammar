// Installs the services of the yara language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "yara/CoreServices.hpp"
#include "yara/generated/Yara/Module.hpp"
#include "yara/references/YaraScopeProvider.hpp"
#include "yara/validation/YaraDocumentValidator.hpp"
#include "yara/validation/YaraValidator.hpp"

namespace yara {

void install_core_module(YaraCoreServices& services) {
  yara::generated::Yara::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<YaraScopeProvider>(services);
  services.documentValidator =
      std::make_unique<YaraDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace yara
