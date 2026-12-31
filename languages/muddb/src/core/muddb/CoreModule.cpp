// Installs the services of the muddb language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "muddb/CoreServices.hpp"
#include "muddb/generated/Muddb/Module.hpp"
#include "muddb/references/MuddbScopeProvider.hpp"
#include "muddb/validation/MuddbDocumentValidator.hpp"
#include "muddb/validation/MuddbValidator.hpp"

namespace muddb {

void install_core_module(MuddbCoreServices& services) {
  muddb::generated::Muddb::installGeneratedModule(services);
  services.scopeProvider = std::make_unique<MuddbScopeProvider>(services);
  services.documentValidator =
      std::make_unique<MuddbDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace muddb
