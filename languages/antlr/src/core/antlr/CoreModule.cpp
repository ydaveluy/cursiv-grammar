// Installs the services of the antlr language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "antlr/CoreServices.hpp"
#include "antlr/generated/Antlr/Module.hpp"
#include "antlr/references/AntlrScopeComputation.hpp"
#include "antlr/references/AntlrScopeProvider.hpp"
#include "antlr/validation/AntlrDocumentValidator.hpp"
#include "antlr/validation/AntlrValidator.hpp"

namespace antlr {

void install_core_module(AntlrCoreServices& services) {
  antlr::generated::Antlr::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<AntlrScopeComputation>(services);
  services.scopeProvider = std::make_unique<AntlrScopeProvider>(services);
  services.documentValidator =
      std::make_unique<AntlrDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace antlr
