// Installs the services of the spass language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "spass/CoreServices.hpp"
#include "spass/generated/Spass/Module.hpp"
#include "spass/references/SpassReferences.hpp"
#include "spass/references/SpassScopeComputation.hpp"
#include "spass/references/SpassScopeProvider.hpp"
#include "spass/validation/SpassDocumentValidator.hpp"
#include "spass/validation/SpassValidator.hpp"

namespace spass {

void install_core_module(SpassCoreServices& services) {
  spass::generated::Spass::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<SpassScopeComputation>(services);
  services.scopeProvider = std::make_unique<SpassScopeProvider>(services);
  services.documentValidator =
      std::make_unique<SpassDocumentValidator>(services);
  services.references = std::make_unique<SpassReferences>(services);
  register_validation_checks(services);
}

}  // namespace spass
